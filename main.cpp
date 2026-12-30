#include <cstdint>
#include <fstream>
#include <chrono>
#include <cstring>
#include <random>
#include <iostream>
#include <SDL2/SDL.h>
#include <string>
#include <cstdlib>

class Chip8
{
public:
    uint8_t registers[16]{};
    uint8_t memory[4096]{};
    uint16_t index{};
    uint16_t pc{};
    uint16_t stack[16]{};
    uint8_t sp{};
    uint8_t delayTimer{};
    uint8_t soundTimer{};
    uint8_t keypad[16]{};
    uint32_t video[64 * 32]{};
    uint16_t opcode{};

    static constexpr unsigned int VIDEO_WIDTH = 64;
    static constexpr unsigned int VIDEO_HEIGHT = 32;

    static const unsigned int START_ADDRESS = 0x200;
    static const unsigned int FONTSET_SIZE = 80;
    static const unsigned int FONTSET_START_ADDRESS = 0x50;

    std::default_random_engine randGen;
    std::uniform_int_distribution<unsigned int> randByte{0, 255};


    uint8_t fontset[FONTSET_SIZE] =
    {
        0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
        0x20, 0x60, 0x20, 0x20, 0x70, // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
        0x90, 0x90, 0xF0, 0x10, 0x10, // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
        0xF0, 0x10, 0x20, 0x40, 0x40, // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90, // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
        0xF0, 0x80, 0x80, 0x80, 0xF0, // C
        0xE0, 0x90, 0x90, 0x90, 0xE0, // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
        0xF0, 0x80, 0xF0, 0x80, 0x80  // F
    };


    typedef void (Chip8::*Chip8Func)();
    Chip8Func table[0x10];
    Chip8Func table0[0x10];
    Chip8Func table8[0x10];
    Chip8Func tableE[0x10];
    Chip8Func tableF[0x100];

    Chip8();

    void LoadROM(char const* filename)
    {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file) {
            std::cerr << "Could not open ROM: " << filename << '\n';
            return;
        }
        std::streamoff size = file.tellg();
        if(size<0 || size > 4096-START_ADDRESS) return; //wont fit
        file.seekg(0, std::ios::beg);
        file.read(reinterpret_cast<char*>(memory + START_ADDRESS), size);
    }

    //Instruction Set
    //00E0: CLS, clear the display
    void OP_00E0()
    {
        memset(video, 0, sizeof(video));
    }
    //00EE: RET, return from subroutine
    void OP_00EE()
    {
        --sp;
        pc = stack[sp];
    }
    //1nnn: JP addr, jump to location nnn
    void OP_1nnn()
    {
        uint16_t address = opcode & 0x0FFFu;
        pc = address;
    }
    //2nnn, CALL addr
    void OP_2nnn()
    {
        uint16_t address = opcode & 0x0FFFu;
        stack[sp] = pc;
        ++sp;
        pc = address;
    }
    //3xkk- SE Vx, byte
    void OP_3xkk()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t byte = opcode & 0x00FFu;
        if (registers[Vx] == byte)
        {
            pc+=2;
        }
    }
    //4xkk- SNE Vx, byte
    void OP_4xkk()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        uint8_t byte = opcode & 0x00FFu;
        if (registers[Vx]!=byte)
        {
            pc+=2;
        }
    }
    //5xy0 - SE Vx, Vy
    void OP_5xy0()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        uint8_t Vy = (opcode & 0x00F0u)>>4u;
        if (registers[Vx]==registers[Vy])
        {
            pc+=2;
        }
    }
    //6xkk - LD Vx, byte
    void OP_6xkk()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        uint8_t byte = opcode & 0x00FFu;
        registers[Vx] = byte;
    }
    //7xkk - ADD Vx, byte
    void OP_7xkk()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        uint8_t byte = opcode & 0x00FFu;
        registers[Vx] += byte;
    }
    void OP_8xy0()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

        registers[Vx] = registers[Vy];
    }
    //8xy1 - OP Vx, Vy
    void OP_8xy1()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

        registers[Vx] |= registers[Vy];
    }
    //8xy2 - AND Vx, Vy
    void OP_8xy2()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

        registers[Vx] &= registers[Vy];
    }
    //8xy2 - XOR Vx, Vy
    void OP_8xy3()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

        registers[Vx] ^= registers[Vy];
    }
    //8xy4 - ADD Vx, Vy
    void OP_8xy4()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;
    	uint16_t sum = registers[Vx] + registers[Vy];
    	registers[Vx] = sum & 0xFFu;
    	registers[0xF] = sum > 255U;
    }
    //8xy5 - SUB Vx, Vy
    void OP_8xy5()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

    	uint8_t flag = registers[Vx] >= registers[Vy];
    	registers[Vx] -= registers[Vy];
    	registers[0xF] = flag;
    }
    //8xy6 - SHR Vx
    //If the least-significant bit of Vx is 1, then VF is set to 1, otherwise 0. Then Vx is divided by 2.
    void OP_8xy6()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    	uint8_t flag = registers[Vx] & 0x1u;
    	registers[Vx] >>= 1;
    	registers[0xF] = flag;
    }
    //8xy7 - SUBN Vx, Vy
    //If Vy > Vx, then VF is set to 1, otherwise 0. Then Vx is subtracted from Vy, and the results stored in Vx.
    void OP_8xy7()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

    	uint8_t flag = registers[Vy] >= registers[Vx];
    	registers[Vx] = registers[Vy] - registers[Vx];
    	registers[0xF] = flag;
    }
    //8xyE - SHL Vx {, Vy}
    //If the most-significant bit of Vx is 1, then VF is set to 1, otherwise to 0. Then Vx is multiplied by 2.
    void OP_8xyE()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

    	uint8_t flag = (registers[Vx] & 0x80u) >> 7u;
    	registers[Vx] <<= 1;
    	registers[0xF] = flag;
    }
    //9xy0 - SNE Vx, Vy
    void OP_9xy0()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;

        if (registers[Vx] != registers[Vy])
        {
            pc += 2;
        }
    }
    //Annn - LD I, addr
    //set I=nnn
    void OP_Annn()
    {
        uint16_t address = opcode & 0x0FFFu;

        index = address;
    }
    //Bnnn - JP V0, addr
    //jump to location nnn+V0
    void OP_Bnnn()
    {
        uint16_t address = opcode & 0x0FFFu;

        pc = registers[0] + address;
    }
    //Cxkk - END Vx, byte
    //set Vx = random byte AND kk
    void OP_Cxkk()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t byte = opcode & 0x00FFu;

        registers[Vx] = randByte(randGen) & byte;
    }
    //Dxyn - DRW Vx, Vy, nibble
    //Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision.
    void OP_Dxyn()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t Vy = (opcode & 0x00F0u) >> 4u;
        uint8_t height = opcode & 0x000Fu;

        // Wrap if going beyond screen boundaries
        uint8_t xPos = registers[Vx] % VIDEO_WIDTH;
        uint8_t yPos = registers[Vy] % VIDEO_HEIGHT;

        registers[0xF] = 0;

        for (unsigned int row = 0; row < height; ++row)
        {
        	if (yPos + row >= VIDEO_HEIGHT) break;
            uint8_t spriteByte = memory[index + row];

            for (unsigned int col = 0; col < 8; ++col)
            {
            	if (xPos + col >= VIDEO_WIDTH) break;
                uint8_t spritePixel = spriteByte & (0x80u >> col);
                uint32_t* screenPixel = &video[(yPos + row) * VIDEO_WIDTH + (xPos + col)];

                // Sprite pixel is on
                if (spritePixel)
                {
                    // Screen pixel also on - collision
                    if (*screenPixel == 0xFFFFFFFF)
                    {
                        registers[0xF] = 1;
                    }

                    // Effectively XOR with the sprite pixel
                    *screenPixel ^= 0xFFFFFFFF;
                }
            }
        }
    }
    //Ex9E - SKP Vx
    //Skip next instruction if key with value of Vx is presses
    void OP_Ex9E()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

        uint8_t key = registers[Vx]&0xF;

        if (keypad[key])
        {
            pc += 2;
        }
    }
    //ExA1 - SKNP Vx
    //skip next instruction if key with value of Vx is not presses.
    void OP_ExA1()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

        uint8_t key = registers[Vx]&0xF;

        if (!keypad[key])
        {
            pc += 2;
        }
    }
    //Fx07 - LD Vx, DT
    //Set Vx = delay timer value
    void OP_Fx07()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

        registers[Vx] = delayTimer;
    }
    //Fx0A - LD Vx, K
    //wait for a key press, store the value of the key in Vx
    void OP_Fx0A()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

        if (keypad[0])
        {
            registers[Vx] = 0;
        }
        else if (keypad[1])
        {
            registers[Vx] = 1;
        }
        else if (keypad[2])
        {
            registers[Vx] = 2;
        }
        else if (keypad[3])
        {
            registers[Vx] = 3;
        }
        else if (keypad[4])
        {
            registers[Vx] = 4;
        }
        else if (keypad[5])
        {
            registers[Vx] = 5;
        }
        else if (keypad[6])
        {
            registers[Vx] = 6;
        }
        else if (keypad[7])
        {
            registers[Vx] = 7;
        }
        else if (keypad[8])
        {
            registers[Vx] = 8;
        }
        else if (keypad[9])
        {
            registers[Vx] = 9;
        }
        else if (keypad[10])
        {
            registers[Vx] = 10;
        }
        else if (keypad[11])
        {
            registers[Vx] = 11;
        }
        else if (keypad[12])
        {
            registers[Vx] = 12;
        }
        else if (keypad[13])
        {
            registers[Vx] = 13;
        }
        else if (keypad[14])
        {
            registers[Vx] = 14;
        }
        else if (keypad[15])
        {
            registers[Vx] = 15;
        }
        else
        {
            pc -= 2;
        }
    }
    //FD15 - LD ST, Vx
    //set delay timer = Vx
    void OP_Fx15()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;

        delayTimer = registers[Vx];
    }
    //Fx18 - LD ST, Vx
    //Set bound timer = Vx
    void OP_Fx18()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        soundTimer = registers[Vx];
    }
    //Fx1E - ADD I, Vx
    //Set I = I+Vx
    void OP_Fx1E()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        index += registers[Vx];
    }
    //Fx29 - LD F, Vx
    //Set I = location of sprite for digital Vx
    void OP_Fx29()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        uint8_t digit = registers[Vx];
        index = FONTSET_START_ADDRESS + (5*digit);
    }
    //Fx33 - LD B, Vx
    //Store BCD representation of Vx in memory locations I, I+1, and I+2
    //The interpreter takes the decimal value of Vx,
    //and places the hundreds digit in memory at location in I, the tens digit at location I+1, and the ones digit at location I+2.
    void OP_Fx33()
    {
        uint8_t Vx = (opcode & 0x0F00u) >> 8u;
        uint8_t value = registers[Vx];

        // Ones-place
        memory[index + 2] = value % 10;
        value /= 10;

        // Tens-place
        memory[index + 1] = value % 10;
        value /= 10;

        // Hundreds-place
        memory[index] = value % 10;
    }
    //Fx55 - LD [I], Vx
    //Store registers V0 through Vx in menory starting at location I
    void OP_Fx55()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        for (uint8_t i = 0; i<=Vx; ++i)
        {
            memory[index + i] = registers[i];
        }
    }
    //Fx65 - LD Vx,[I]
    //read registers V0 through Vx from memory starting at location I
    void OP_Fx65()
    {
        uint8_t Vx = (opcode & 0x0F00u)>>8u;
        for (uint8_t i = 0; i<=Vx;++i)
        {
            registers[i] = memory[index+i];
        }
    }


	void Table0(){
    	((*this).*(table0[opcode & 0x000Fu]))();
    }

	void Table8(){
    	((*this).*(table8[opcode & 0x000Fu]))();
    }

	void TableE(){
    	((*this).*(tableE[opcode & 0x000Fu]))();
    }

	void TableF(){
    	((*this).*(tableF[opcode & 0x00FFu]))();
    }

	void OP_NULL()
    {}


    void Cycle()
    {
        opcode = (memory[pc]<<8u) | memory[pc+1];
        pc+=2;
        ((*this).*(table[(opcode & 0xF000u)>>12u]))();
        if (delayTimer > 0)
        {
            --delayTimer;
        }
        if (soundTimer>0)
        {
            --soundTimer;
        }
    }

/*
    Chip8() : randGen(std::chrono::system_clock_now().time_since_epoch().count())
    {
        randByte = std::uniform_int_distribution<uint8_t>(0, 255U);
    } */

};

Chip8::Chip8()
    : randGen(std::chrono::system_clock::now().time_since_epoch().count())
{
    pc = START_ADDRESS;

    for (unsigned int i = 0; i < FONTSET_SIZE; ++i)
    {
        memory[FONTSET_START_ADDRESS + i] = fontset[i];
    }


    //set up a function pointer table
	table[0x0] = &Chip8::Table0;
	table[0x1] = &Chip8::OP_1nnn;
	table[0x2] = &Chip8::OP_2nnn;
	table[0x3] = &Chip8::OP_3xkk;
	table[0x4] = &Chip8::OP_4xkk;
	table[0x5] = &Chip8::OP_5xy0;
	table[0x6] = &Chip8::OP_6xkk;
	table[0x7] = &Chip8::OP_7xkk;
	table[0x8] = &Chip8::Table8;
	table[0x9] = &Chip8::OP_9xy0;
			table[0xA] = &Chip8::OP_Annn;
			table[0xB] = &Chip8::OP_Bnnn;
			table[0xC] = &Chip8::OP_Cxkk;
			table[0xD] = &Chip8::OP_Dxyn;
			table[0xE] = &Chip8::TableE;
			table[0xF] = &Chip8::TableF;

			for (size_t i = 0; i<=0x10; i++){
				table0[i] = &Chip8::OP_NULL;
				table8[i] = &Chip8::OP_NULL;
				tableE[i] = &Chip8::OP_NULL;
			}

			table0[0x0] = &Chip8::OP_00E0;
			table0[0xE] = &Chip8::OP_00EE;

			table8[0x0] = &Chip8::OP_8xy0;
			table8[0x1] = &Chip8::OP_8xy1;
			table8[0x2] = &Chip8::OP_8xy2;
			table8[0x3] = &Chip8::OP_8xy3;
			table8[0x4] = &Chip8::OP_8xy4;
			table8[0x5] = &Chip8::OP_8xy5;
			table8[0x6] = &Chip8::OP_8xy6;
			table8[0x7] = &Chip8::OP_8xy7;
			table8[0xE] = &Chip8::OP_8xyE;

			tableE[0x1] = &Chip8::OP_ExA1;
			tableE[0xE] = &Chip8::OP_Ex9E;

			for (size_t i = 0; i<=0x100; i++){
				tableF[i] = &Chip8::OP_NULL;
			}

			tableF[0x07] = &Chip8::OP_Fx07;
			tableF[0x0A] = &Chip8::OP_Fx0A;
			tableF[0x15] = &Chip8::OP_Fx15;
			tableF[0x18] = &Chip8::OP_Fx18;
			tableF[0x1E] = &Chip8::OP_Fx1E;
			tableF[0x29] = &Chip8::OP_Fx29;
			tableF[0x33] = &Chip8::OP_Fx33;
			tableF[0x55] = &Chip8::OP_Fx55;
			tableF[0x65] = &Chip8::OP_Fx65;
}


class Platform {
	public:
		Platform(char const* title, int windowWidth, int windowHeight, int textureWidth, int textureHeight){
			SDL_Init(SDL_INIT_VIDEO);
		    window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, windowWidth, windowHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
		    SDL_RenderSetLogicalSize(renderer, textureWidth, textureHeight);
			renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
			texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, textureWidth, textureHeight);
		}

		~Platform(){
			SDL_DestroyTexture(texture);
			SDL_DestroyRenderer(renderer);
			SDL_DestroyWindow(window);
			SDL_Quit();
		}

		void Update(void const* buffer, int pitch){
			SDL_UpdateTexture(texture, nullptr, buffer, pitch);
			SDL_RenderClear(renderer);
			SDL_RenderCopy(renderer, texture, nullptr, nullptr);
			SDL_RenderPresent(renderer);
		}

	    bool ProcessInput(uint8_t* keys){
			    static const SDL_Keycode keymap[16] = {
				    SDLK_x, SDLK_1, SDLK_2, SDLK_3, SDLK_q, SDLK_w, SDLK_e, SDLK_a,
				    SDLK_s, SDLK_d, SDLK_z, SDLK_c, SDLK_4, SDLK_r, SDLK_f, SDLK_v};
			    bool quit = false;
			    SDL_Event event;

			    while (SDL_PollEvent(&event)) {
				    if (event.type == SDL_QUIT) quit = true;
				    if (event.type != SDL_KEYDOWN && event.type != SDL_KEYUP) continue;

				    if (event.key.keysym.sym == SDLK_ESCAPE) quit = true;
				    for (int i = 0; i < 16; ++i)
					    if (event.key.keysym.sym == keymap[i])
						    keys[i] = (event.type == SDL_KEYDOWN);
			    }
			    return quit;
		    }
	private:
		SDL_Window* window{};
		SDL_Renderer* renderer{};
		SDL_Texture* texture{};
};


int main(int argc, char** argv){
	if(argc!=4){
		std::cerr<<"Usage: "<<argv[0]<<" <Scale> <Delay> <ROM>\n";
		std::exit(EXIT_FAILURE);
	}

	int videoScale = std::stoi(argv[1]);
	int cycleDelay = std::stoi(argv[2]);
	char const* romFilename = argv[3];

    Platform platform("CHIP-8 Emulator", Chip8::VIDEO_WIDTH * videoScale, Chip8::VIDEO_HEIGHT * videoScale, Chip8::VIDEO_WIDTH, Chip8::VIDEO_HEIGHT);

	Chip8 chip8;
	chip8.LoadROM(romFilename);

	int videoPitch = sizeof(chip8.video[0]) * Chip8::VIDEO_WIDTH;

	auto lastCycleTime = std::chrono::high_resolution_clock::now();
	bool quit = false;

	while(!quit){
		quit = platform.ProcessInput(chip8.keypad);

		auto currentTime = std::chrono::high_resolution_clock::now();
		float dt = std::chrono::duration<float, std::chrono::milliseconds::period>(currentTime - lastCycleTime).count();

		if(dt>cycleDelay){
			lastCycleTime = currentTime;
			chip8.Cycle();
			platform.Update(chip8.video, videoPitch);
		}
	}
	return 0;
};
