#include <stdbool.h>
#include <stdlib.h>
#include <assert.h>
#include <stdio.h>
#include <math.h>
#define PS2_BASE			0xFF200100
#define PS2_DUAL_BASE		0xFF200108
//#define LED_BASE			0xFF200000

#define RLEDs ((volatile long *) 0xFF200000)

#define X_RES 320
#define Y_RES 240

#define VGA_BASE 0xFF203020
#define BLACK 0x0000
#define RED 0xF800
#define WHITE 0xFFFF

/*==================STRUCTS==================*/

typedef struct VGA {
    volatile int front_buffer;
    volatile int back_buffer;
    volatile short x_res;
    volatile short y_res;
    volatile int status;
    volatile int control;
} VGA;

enum Planet {
    MOON,
    MARS,
    DARSAN,
    EARTH
};

enum State {
    TITLE,
    START,
    CHANGE_ANGLE,
    CHANGE_SPEED,
    CHANGE_PLANET,
    CHANGE_MASS,
    ANIMATION,
    END
};

struct PS2 {
    volatile unsigned char data;  // 8 bits of data
    volatile unsigned char RVALID; //7 bits of unused, and the leftmost bit is RVALID
    volatile short int RAVAIL; // 16 bits of RAVAIL
    volatile int control; //ps2 control register, dont have to worry about it
};


/*==================GLOBALS==================*/

bool LEFT_MOUSE_CLICK;
bool RIGHT_MOUSE_CLICK;
int X_SIGN_BIT;
int Y_SIGN_BIT;

bool READY_TO_READ;

int BYTE0 = 0;
int BYTE1 = 0;
int BYTE2 = 0;

int current_byte = 0;

//half of 640 x 320
int X_POSITION= 160;
int Y_POSITION = 120;

int NEW_X_POSITION= 160;
int NEW_Y_POSITION = 120;

int CURRENT_TEXT_IDX = 0;


struct PS2 *const keyboard = ((struct PS2 *) PS2_DUAL_BASE);
struct PS2 *const mouse = ((struct PS2 *) PS2_BASE);



/*==================BITMAPS==================*/

#include "assets/bitmaps.inc"



/*==================FUNCTION PROTOTYPES==================*/

//waits for the v_sync signal to be high
void wait_for_v_sync(VGA *vga);
//initializes the VGA
void initializeVGA(VGA *vga);
//plots a pixel at the x, y coordinate with the color
void plotPixel(int x, int y, short int color);
//plots a letter at the x, y
//uses the character buffer on the De1-SoC
void plotLetter(int x, int y, char letter);
//plots a string at the x, y
void plotString(int x, int y, char *string);
//plots a box at the x, y coordinate with the width, height, outline color, and fill color
void plotBox(int x, int y, int width, int height, short int outline_color, short int fill_color);
//plot background
void plotBackground(enum State state, enum Planet planet);
//clears the screen with the color
void voidScreen(short int color);
//plots the rocket after given an angle in degrees
void plotRocket(const int x_offset, const int y_offset, const double angle, const bool flame_on);
//clears the character buffer
void clearCharacters(char c);
//master drawing function
void drawCurrentScene(enum State state, enum Planet planet, double angle, int cursor_x, int cursor_y);
//draws the cursor
void drawCursor(int x, int y);
//gets the mouse data
void getMouseData();
//gets the keyboard data
void getKeyBoardData(char *CURRENT_TEXT);
//init mouse
void initializeMouse();

/*==================GLOBALS==================*/
//using 320 x 240 vga resolution
volatile int pixel_buffer_start; 
short int Buffer1[240][512];
short int Buffer2[240][512];

int main() 
{

    int TEXT_LENGTH = 20; // size of the array
    char *CURRENT_TEXT = (char *)malloc(TEXT_LENGTH * sizeof(char)); // allocate memory
    //declare an instance of the VGA struct and initialize it
    //to the base address of the VGA



    VGA *vga = (VGA *) VGA_BASE;
    
    //initialize the VGA
    initializeVGA(vga);
    initializeMouse();

    //main loop
    while (1)
    {   
        //POLLING TASKS HERE (MOUSE, KEYBOARD, ETC:)
        getMouseData();
        getKeyBoardData(CURRENT_TEXT);
        if(LEFT_MOUSE_CLICK)
        {
            // printf("left mouse clicked");
        }
        if(RIGHT_MOUSE_CLICK)
        {
            // printf("right mouse clicked ");
        }

        char mouse_pos[25];
        sprintf(mouse_pos, "X: %d, Y: %d", X_POSITION, Y_POSITION);
        plotString(0, 0, mouse_pos);
        

    
        //draw everything
        drawCurrentScene(START, MARS, 0, X_POSITION, Y_POSITION);
        //write a 1 to the vga front buffer to swap buffers
        vga->front_buffer = 1;
        //polling loop while waiting for the swap to happen
        while (vga->status & 0x01);
        pixel_buffer_start = vga->back_buffer;
    }
    free(CURRENT_TEXT);
    return 0;
}

void initializeVGA(VGA *vga)
{
    //set the resolution to 320 x 240
    assert(vga->x_res == 320);
    assert(vga->y_res == 240);

    //set buffer 1 to the back buffer
    vga->back_buffer = (int) &Buffer1;
    //wait for buffer swap
    wait_for_v_sync(vga);
    //initialize the pointer to the pixel buffer
    pixel_buffer_start = vga->front_buffer;
    voidScreen(BLACK);

    //set buffer 2 to the back buffer
    vga->back_buffer = (int) &Buffer2;
    //set the pixel_buffer_start to the back (drawing) buffer
    pixel_buffer_start = vga->back_buffer;
    voidScreen(BLACK);
    clearCharacters(' ');
}

void wait_for_v_sync(VGA *vga)
{
    vga->front_buffer = 1; //start the synchronization process
    while (vga->status & 0x01);
}

void plotPixel(int x, int y, short int color)
{
    if (x > 320 || x < 0 || y > 240 || y < 0) return;
    volatile short int *pixel_address = (short int *) (pixel_buffer_start + (y << 10) + (x << 1));
    *pixel_address = color;
}

void plotBox(int x, int y, int width, int height, short int outline_color, short int fill_color)
{
    //loop through the width and height of the box, plot pixel 
    for(int i = 0; i < width; i++)
    {
        for(int j = 0; j < height; j++)
        {
            if(i == 0 || i == width - 1 || j == 0 || j == height - 1)
            {
                plotPixel(x + i, y + j, outline_color);
            }
            else
            {
                plotPixel(x + i, y + j, fill_color);
            }
        }
    }
}

void voidScreen(short int color)
{   
    //clear the video buffer
    for (int x = 0; x < X_RES; x++)
        for (int y = 0; y < Y_RES; y++)
            plotPixel(x, y, color);
}

void plotLetter(int x, int y, char letter)
{
    assert(x >= 0);
    assert(y >= 0);
    assert(x <= 79);
    assert(y <= 59);

    char* character_buffer = (char*) 0x09000000;

    //print the x and y coordinates
    // printf("X: %d, Y: %d\n", x, y);

    char* character_address = (char*) (character_buffer + (y << 7) + x);

    // printf("Character address: %x\n", character_address);

    *character_address = letter;
}


void plotString(const int init_x, const int init_y, char *string)
{
    //asserts
    assert(init_x >= 0);
    assert(init_y >= 0);
    assert(init_x <= 79);
    assert(init_y <= 59);

    int x;
    int y;
    //loop through string
    for (int i = 0; string[i] != '\0'; i++)
    {
        x = init_x + i;
        y = init_y;
        //check if x is out of bounds, if so move it to 0
        if (x > 79)
        {
            x = x % 80;
            y++;
        }
        //check bounds for y
        if (y == 60)
            y = 0;

        plotLetter(x, y, string[i]);
    }
}

void plotBackground(enum State state, enum Planet planet)
{
    for (int y = 0; y < Y_RES; y++)
    {
        for (int x = 0; x < X_RES; x++)
        {
            switch (planet)
            {
                case MARS:
                    plotPixel(x, y, mars[X_RES * y + x]);
                    break;
                case MOON:
                    plotPixel(x, y, moon[X_RES * y + x]);
                    break;  
                case DARSAN:
                    plotPixel(x, y, darsanplanet[X_RES * y + x]);
                    break;
                default:
                    return;
            }
        }
    }
}

void plotRocket(const int x_offset, const int y_offset, double angle, const bool flame_on) 
{   

    //check angle
    if (angle == 0)
    {
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++)
            {
                if(flame_on ? rocket_flame[y * 64 + x] : rocket[y * 64 + x] == 0xf81f || flame_on ? rocket_flame[y * 64 + x] : rocket[y * 64 + x] == 0xf81e) continue;
                plotPixel(x + x_offset, y + y_offset, flame_on ? rocket_flame[y * 64 + x] : rocket[y * 64 + x]);
            }
    }
    else
    {   
        //convert radians
        angle = angle * M_PI / 180;

        //use rotation matrix formulas to plot the rocket upon rotation
        //the loops will use the tru x and y to traverse the array, but the plot_x and plot_y will
        //be determined using sign and cos
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++)
            {
                if (flame_on ? rocket_flame[y * 64 + x] : rocket[y * 64 + x] == 0xf81f || flame_on ? rocket_flame[y * 64 + x] : rocket[y * 64 + x] == 0xf81e)
                    continue;
                plotPixel(x_offset + (x*cos(angle) - y*sin(angle)), y_offset + (x*sin(angle) + y*cos(angle)), flame_on ? rocket_flame[y * 64 + x] : rocket[y * 64 + x]);
            }
    }
}

void clearCharacters(char c)
{
    for (int y = 0; y < 60; y++)
        for (int x = 0; x < 80; x++)
            plotLetter(x, y, c);
}

void drawCurrentScene(enum State state, enum Planet planet, double angle, int cursor_x, int cursor_y)
{
    plotBackground(state, planet);  
    switch (state)
    {
        case START:
            plotRocket(128, 150, angle, false);
            plotBox(0, 100, 50, 12, WHITE, (cursor_x < 50 && cursor_y > 100 && cursor_y < 112) ? RED : BLACK);
            char* angle_string; 
            sprintf(angle_string, "Angle: %.3d", angle);
            plotString(1, 26, angle_string);
            break;
        case ANIMATION:
            break;
        case END:
            break;
        default:
            break;
    }
    drawCursor(cursor_x, cursor_y);
}

void drawCursor(int x, int y)
{
    for (int i = 0; i < 16; i++)
        for (int j = 0; j < 16; j++)
        {
            if (cursor[i * 16 + j] == BLACK) continue;
            plotPixel(x + i, y + j, cursor[i * 16 + j]);
        }
}



void getKeyBoardData(char *CURRENT_TEXT)
{
    int read_valid = keyboard->RVALID & 0b10000000;
    if(read_valid)
    {
        //get the make code and determine which char to return
        int PS2_data = keyboard->data;
        BYTE0 = BYTE1;
        BYTE1 = BYTE2;
        BYTE2 = PS2_data;
    }
    //this means that a key has been released
    if (BYTE1 == 0xF0) 
    {
        switch (BYTE2) 
        {
            case 0x16: // one pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '1';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            case 0x1E: // two pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '2';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            case 0x26: // three pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '3';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            case 0x25: // four pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '4';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            case 0x2E: // five pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '5';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            case 0x36: // six pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '6';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                
                break;
            case 0x3D: // seven pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '7';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                
                break;
            case 0x3E: // eight pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '8';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                
                break;
            case 0x46: // nine pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '9';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                
                break;
            case 0x49: // period ' . ' pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '.';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                
                break;
            case 0x4E: // minues sign ' - ' pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = '-';
                    CURRENT_TEXT_IDX++;
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            case 0x66: // backspace pressed
                if(READY_TO_READ)
                {
                    READY_TO_READ = false;
                    CURRENT_TEXT_IDX = CURRENT_TEXT_IDX - 1;
                    CURRENT_TEXT[CURRENT_TEXT_IDX] = ' ';
                    // printf("%s\n", CURRENT_TEXT);
                }
                
                break;
            default:
                break;
            
        }
    }
    else
    {
        READY_TO_READ = true;
    }
    
    *RLEDs = BYTE2;
}



//get the last 3 bits always, 
// void getMouseData()
// {
//     int read_valid = mouse->RVALID & 0b10000000;
//     char* poo;
//     // sprintf(poo, "%i", (int) mouse->RVALID);
//     // clearCharacters(' ');
//     // plotString(0, 0, poo);
//     printf("current byte: %d\n", current_byte);   
//     if(read_valid)
//     {
//         // printf("Dog\n");
//         int PS2_data = mouse->data;
//         if(current_byte == 0)
//         {
//             LEFT_MOUSE_CLICK = (PS2_data & 0b1);
//             RIGHT_MOUSE_CLICK = (PS2_data & 0b10);
//             X_SIGN_BIT = (PS2_data & 0b10000);
//             Y_SIGN_BIT = (PS2_data & 0b100000);
//         }
//         else if(current_byte == 1)
//         {
//             //if the sign is negative
//             if(X_SIGN_BIT)
//             {
//                 if(X_POSITION < ((PS2_data ^ 0b11111111) + 1))
//                 {
//                     NEW_X_POSITION = 0;
//                 }
//                 else{
//                     NEW_X_POSITION = X_POSITION - ((PS2_data ^ 0b11111111) + 1);
//                 }
//             }
//             else
//             {
//                 if(X_POSITION + PS2_data > 320)
//                 {
//                     NEW_X_POSITION = 320;
//                 }
//                 else
//                 {
//                     NEW_X_POSITION = X_POSITION+ PS2_data;
//                 }
//             }
//            X_POSITION = NEW_X_POSITION;
//         }
//         else if(current_byte == 2)
//         {
//             if(Y_SIGN_BIT)
//             {
//                 if(Y_POSITION < ((PS2_data ^ 0b11111111) + 1))
//                 {
//                     NEW_Y_POSITION = 0;
//                 }
//                 else{
//                     NEW_Y_POSITION = Y_POSITION - ((PS2_data ^ 0b11111111) + 1);
//                 }
//             }
//             else
//             {
//                 if(Y_POSITION + PS2_data > 240)
//                 {
//                     NEW_Y_POSITION = 240;
//                 }
//                 else
//                 {
//                     NEW_Y_POSITION = Y_POSITION + PS2_data;
//                 }
//             }
//             Y_POSITION = NEW_Y_POSITION;
//         }
        
//         current_byte++;
//         if(current_byte == 3)
//         {
//             current_byte = 0;
//         }
//     }
   
// }


void getMouseData()
{
    int read_valid = mouse->RVALID & 0b10000000;
    char* poo;
    // sprintf(poo, "%i", (int) mouse->RVALID);
    // clearCharacters(' ');
    // plotString(0, 0, poo);
    int PS2_data;

    // printf("current byte: %d\n", current_byte);   
    if(read_valid)
    {
        // printf("Dog\n");
        PS2_data = mouse->data;
 
        LEFT_MOUSE_CLICK = (PS2_data & 0b1);
        RIGHT_MOUSE_CLICK = (PS2_data & 0b10);
        X_SIGN_BIT = (PS2_data & 0b10000);
        Y_SIGN_BIT = (PS2_data & 0b100000);
        
        PS2_data = mouse->data;

        //if the sign is negative
        if(X_SIGN_BIT)
        {   
            char dumbo[20];
            sprintf(dumbo, "dx: -%d", (PS2_data ^ 0b11111111));
            plotString(0, 1, dumbo);
            if(X_POSITION < ((PS2_data ^ 0b11111111) + 1))
            {
                NEW_X_POSITION = 0;
            }
            else
            {
                NEW_X_POSITION = X_POSITION - ((PS2_data ^ 0b11111111) + 1);
            }
        }
        else
        {
            char dumbo[20];
            sprintf(dumbo, "dx: %d", (PS2_data ^ 0b11111111));
            plotString(0, 1, dumbo);          
            if(X_POSITION + PS2_data > 320)
            {
                NEW_X_POSITION = 320;
            }
            else
            {
                NEW_X_POSITION = X_POSITION+ PS2_data;
            }
        }
        X_POSITION = NEW_X_POSITION;
        
   
        PS2_data = mouse->data;
        if(Y_SIGN_BIT)
        {
            char dumbo[20];
            sprintf(dumbo, "dy: -%d", (PS2_data ^ 0b11111111));
            plotString(0, 2, dumbo);            
            if(Y_POSITION < ((PS2_data ^ 0b11111111) + 1))
            {
                NEW_Y_POSITION = 0;
            }
            else{
                NEW_Y_POSITION = Y_POSITION - ((PS2_data ^ 0b11111111) + 1);
            }
        }
        else
        {
            char dumbo[20];
            sprintf(dumbo, "dy: %d", (PS2_data ^ 0b11111111));
            plotString(0, 2, dumbo);              
            if(Y_POSITION + PS2_data > 240)
            {
                NEW_Y_POSITION = 240;
            }
            else
            {
                NEW_Y_POSITION = Y_POSITION + PS2_data;
            }
        }
        Y_POSITION = NEW_Y_POSITION;
        
        

    }
   
}

void initializeMouse()
{
    // mouse->data = 0xff;
    // while (mouse->data != 0xfa);
    mouse->data = 0xff;
    while(mouse->data != 0x00);

    //enable streaming
    mouse->data = 0xf4;
    while(mouse->data != 0xfa);

    //set sample to 40
    mouse->data = 0xf3;
    while(mouse->data != 0xfa);
    mouse->data = 200;
    while(mouse->data != 0xfa);
}
