#include <iostream>
#include <fstream>
#include <array>
#include <string>

/**
 * Instruction format for multibyte instructions:
 * - First six bits generally have opcode for the basic instruction
 * - Seventh bit is the D field: generally the "direction", 1 = REG field is is destination, 0 = REG field is the source; the W field specifies byte/word operations (0 and 1, respectively)
 * - There can be additional bit fields: S,V, or Z - S pairs with W to specific sign extension of immediate fields in arithmetic operations (1 = sign-extend 8-bit immediate data to 16 bits if W = 1); V indicates single or variable length bit shits and rotates (0 = single, 1 = bits specified in CL register); Z is a compare bit with zero flag in conditional repeat and loop instructions (0 = repeat/loop while zero flag is clear, 1 = repeat/loop while zero flag is set).
 * - Next byte usually specifies operands:
 * - MOD (mode) field specifies whether one or both of operands are in memory or registers
 * - REG (register) field specifies a register in one of the operands
 * - R/M depends on mode (MOD field). 11 = register-to-register mode, so R/M specifies the other register. For memory mode R/M specifies how the effective address of the memory operand is calculated.
 */

#define OPCODE_OFFSET (2)
#define OPCODE_MASK (0x3F)

#define OPCODE_MOV (0x22)
#define OPCODE_ADD_WTIH_REG_TO_EITHER (0x00)
#define OPCODE_ADD_IMM (0x20)	 /** Add immediate to register/memory */
#define OPCODE_ADD_IMM_ACCUMULATOR (0x01)
#define OPCODE_SUB
#define OPCODE_MOV_IMM 

#define OPCODE_D_MASK (0x2)
#define OPCODE_D_OFFSET (1)
#define OPCODE_W_MASK (0x1)
#define OPCODE_W_OFFSET (0)

enum MOD_ENCODING {
	MEMORY_MODE_NO_DISPLACEMENT,
	MEMORY_MODE_8BIT_DISPLACEMENT,
	MEMORY_MODE_16BIT_DISPLACEMENT,
	MEMORY_MODE_REGISTER			// MOD REGISTER TO REGISTER
};

enum REG_ENCODING {
	REG_ENCODING_AL_AX = 0,
	REG_ENCODING_CL_CX = 1,
	REG_ENCODING_DL_DX = 2,
	REG_ENCODING_BL_BX = 3,
	REG_ENCODING_AH_SP = 4,
	REG_ENCODING_CH_BP = 5,
	REG_ENCODING_DH_SI = 6,
	REG_ENCODING_BH_DI = 7
};

std::array<std::string, 16> REG_ENCODINGS = {
	"al", "ax",
	"cl", "cx",
	"dl", "dx",
	"bl", "bx",
	"ah", "sp",
	"ch", "bp",
	"dh", "si",
	"bh", "di"
};

class parse_exception : public std::exception {
public:
	enum class error_code {
		NONE,
		ERROR_UNSPECIFIED,
		ERROR_UNRECOGNIZED_OPCODE,
		ERROR_INVALID_ENCODING,
	};

	explicit parse_exception(const parse_exception::error_code& error, std::string message) : 
		std::exception(), 
		_error(error),
		_message(message) {
	}

	parse_exception(const parse_exception& other) : 
		std::exception(other), 
		_error(other._error), 
		_message(other._message) {

	}

	explicit parse_exception(parse_exception& other) : parse_exception(other._error, other._message) {

	}

	const char* what() noexcept {
		return _message.c_str();
	}

private:
	std::string _message;

	error_code _error;
};

struct opcode_details {
	std::uint8_t opcode;
	std::uint8_t w;
	std::uint8_t d;

	std::uint8_t value;
	
	opcode_details(std::uint8_t value) {
		this->value = value;
		opcode = ((value >> OPCODE_OFFSET) & OPCODE_MASK);
		w = ((value >> OPCODE_W_OFFSET) & OPCODE_W_MASK);
		d = ((value >> OPCODE_D_OFFSET) & OPCODE_D_MASK);
	}
};

static void decode_stream(std::fstream & const input_stream) {
	std::uint8_t opcode_byte;

	while (input_stream >> opcode_byte) {

		struct opcode_details opcode { opcode_byte };

		// Then do we have a mov instruction here? That coudld allow us to figure out what is happening right now.
		switch (opcode.opcode)
		{
		case OPCODE_MOV:
			std::uint8_t arg;

			// Register/memory to/from register
			if (!(input_stream >> arg))
			{
				std::cerr << "reached end of input stream\n\n";
			}
			else
			{
				// Extracting the byte of arguments.
				std::uint8_t mod = arg >> 6;
				std::uint8_t reg = (arg >> 3) & 0x7;
				std::uint8_t rm = arg & 0x7;

				switch (mod)
				{
				case MEMORY_MODE_REGISTER:
				{
					// With MOD=11 it is register to register mode
					std::cout << "mov ";
					std::uint8_t w = (opcode & OPCODE_W_MASK) >> OPCODE_W_OFFSET;
					auto reg_encoded = REG_ENCODINGS[reg * 2 + w];
					auto rm_encoded = REG_ENCODINGS[rm * 2 + w];

					// D = 0 instruction source specified in the REG field
					// D = 1 instruction destination is specified in the REG field
					if (opcode.d)
					{
						std::cout << reg_encoded << ", " << rm_encoded << "\n";
					}
					else
					{
						std::cout << rm_encoded << ", " << reg_encoded << "\n";
					}
				}
				break;
				default:
					std::cerr << "requested mod not available: " << mod << "\n";
					break;
				}
			}

			break;

		case OPCODE_ADD_IMM:
			break;

		case OPCODE_ADD_IMM_ACCUMULATOR:
		{
			if (0 != opcode.d) {
				std::cerr << "encoding error: add immediate to accumulator with d = 1 not supported";
				throw parse_exception(parse_exception::error_code::ERROR_INVALID_ENCODING, "ADD (immediate to accumulator does not support d=1");
			}

			if (!(input_stream >> arg)) {
				std::cerr << "reached end of input stream\n\n";
				throw parse_exception(parse_exception::error_code::ERROR_UNRECOGNIZED_OPCODE, "ADD (immediate to accumulator) does not support d=1");
			}

			std::cout << "add ";
			if (opcode.w == 0) 
			{
				std::cout << arg;
			}
			else
			{
				std::uint16_t word_arg = arg;
				if (!(input_stream >> arg)) {
					std::cerr << "reached end of input stream\n\n";
					throw parse_exception(parse_exception::error_code::ERROR_INVALID_ENCODING, "ADD (immediate to accumulator) missing second data byte");
				}

				word_arg += std::uint16_t{ arg } << 8;
				std::cout << word_arg << "\n";
			}
		}
			break;

		default:
			std::cerr << "Unsupported instruction\n";
			throw parse_exception(parse_exception::error_code::ERROR_UNRECOGNIZED_OPCODE, "Received unsupported instruction");
		}
	}
}


int main(int argc, char *argv[]) {
	if (argc == 1) {
		std::cout << "usage: idecode.exe input" << std::endl;
		return 1;
	}
	
	// Otherwise, we can return accordingly.
	std::fstream input_file;
	input_file.open(argv[1], std::ios::in | std::ios::binary);
	if (!input_file.is_open()) {
		std::cout << "error opening input" << std::endl;
	}
	
	std::cout << "; " << argv[1] << "\n\n";
	std::cout << "bits 16\n\n";

	decode_stream(input_file);

	input_file.close();

	return 0;
}

