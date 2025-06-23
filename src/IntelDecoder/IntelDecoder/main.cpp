#include <iostream>
#include <fstream>
#include <array>
#include <string>

#define OPCODE_OFFSET (2)
#define OPCODE_MASK (0x3F)

#define OPCODE_MOV (0x22)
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

static void decode_stream(std::fstream &input_stream) {
	std::uint8_t opcode;

	while (input_stream >> opcode) {
		// Then do we have a mov instruction here? That coudld allow us to figure out what is happening right now.
		if (((opcode >> OPCODE_OFFSET) & OPCODE_MASK) == OPCODE_MOV)
		{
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
					if ((opcode & OPCODE_D_MASK) >> OPCODE_D_OFFSET)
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
		}
		else
		{
			std::cerr << "Unsupported instruction\n";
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

