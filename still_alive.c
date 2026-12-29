#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <string.h>
#include <conio.h>
#include <signal.h>

volatile sig_atomic_t running = 1;

void handleExit(int sig) {
    (void)sig;
    running = 0;
}

typedef struct {
    int width, height;
    char *buff;
} Screen;

typedef struct {
    int height,width;
    char **lines;
} Image;

typedef struct {
    Image *image;
    int count;
} ImageArray;

typedef struct{
    float start,end;
    char *content;
} Text;

typedef struct {
    Text *text;
    int count;
} TextArray;

typedef struct{
    int imgIdx;
    float timestamp;
} ImageTime;

void imageLoad(ImageArray* ia, char* path) {
    FILE *fp = fopen(path, "r");
    if(!fp) return;
    char in[300]; bool newImg = 1;
    while(fgets(in, sizeof(in), fp)) {
        in[strcspn(in, "\r\n")] = '\0';
        if(strcmp(in, "end") == 0) {
            newImg = 1;
            continue;
        }
        if(newImg) {
            ia->count++;
            ia->image = realloc(ia->image, sizeof(Image) * ia->count);
            Image *cur = &ia->image[ia->count-1];
            cur->height = 0; cur->width = 0;
            cur->lines = NULL;
            newImg = 0;
        }
        Image *cur = &ia->image[ia->count-1];
        cur->height++;
        cur->lines = realloc(cur->lines, sizeof(char*) * cur->height);
        cur->lines[cur->height-1] = malloc(sizeof(char) * (strlen(in)+1));
        strcpy(cur->lines[cur->height-1], in);
        cur->width = (int)fmax(strlen(cur->lines[cur->height-1]), cur->width);
    }
    fclose(fp);
}

void textLoad(TextArray *ta, char *path) {
    FILE *fp = fopen(path, "r");
    if(!fp) return;
    char in[300];
    while(fgets(in, sizeof(in), fp)) {
        in[strcspn(in, "\r\n")] = '\0';
        ta->count++; 
        ta->text = realloc(ta->text, sizeof(Text) * ta->count);
        char line[250]=""; 
        Text *curr = &ta->text[ta->count-1];
        sscanf(in, "%f|%f|%249[^\n]", &curr->start, &curr->end, line);
        curr->content = malloc(sizeof(char) * strlen(line)+1);
        strcpy(curr->content, line);
    }
    fclose(fp);
}


#define IMGTCOUNT 20

int main() {
    printf("Lock at 4:3 ratio? [Y/N]\n");
    bool lockRatio = 1;
    while(1) {
        char ch = toupper(_getch());
        if(ch == 'Y') { lockRatio = 1; break; }
        if(ch == 'N') { lockRatio = 0; break; }
    }

    char *bgColors[6] = {
        "\x1b[0m", "\x1b[48;2;18;18;18m","\x1b[48;2;122;46;0m",
        "\x1b[40m","\x1b[48;2;8;20;36m","\x1b[107m"
    };
    char *fgColors[6] = {
        "\x1b[0m","\x1b[38;2;255;182;0m", "\x1b[38;2;255;210;65m",
        "\x1b[92m","\x1b[96m", "\x1b[30m", 
    };

    printf("Select color mode:\n"
           "0: Default (Black / Bright White)\n"
           "1: Portal 1 (Dark Grey / Bright Amber)\n"
           "2: Portal 2 (Orange / Bright Amber)\n"
           "3: Terminal (Black / Bright Green)\n"
           "4: Aperture Blue (Navy / Bright Cyan)\n"
           "5: Inverted (Bright White / Black)\n"
    );
    int color = 0;
    while(1) {
        int pick = _getch() - '0';
        if(pick >= 0 && pick < 9) {
            color = pick;
            break;
        }
    }


    Screen sc; sc.width = 0; sc.height = 0; sc.buff = NULL; 
    TextArray lyrics; lyrics.text = NULL; lyrics.count = 0;
    TextArray credits; credits.text = NULL; credits.count = 0;
    ImageArray ia; ia.image = NULL; ia.count = 0;
    float imgOffset = 0.5;
    ImageTime imgTimes[IMGTCOUNT] = {
        {0, 23.2+imgOffset}, {1, 36+imgOffset}, {0, 38+imgOffset}, {2, 46.26+imgOffset}, {0, 50+imgOffset},  
        {3, 70.4+imgOffset}, {6,75.5+imgOffset}, {4, 82.3+imgOffset}, {5,88+imgOffset}, {6, 98+imgOffset},
        {2, 100+imgOffset}, {0, 102+imgOffset}, {7, 128+imgOffset}, {8, 138+imgOffset}, {9, 142+imgOffset},
        {1, 144+imgOffset}, {0, 146+imgOffset}, {2, 150+imgOffset}, {6, 153+imgOffset}, {0, 154+imgOffset}
    };
    int imgtidx = 0;
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    int prevW = 0, prevH = 0;

    imageLoad(&ia, "images.txt");
    textLoad(&lyrics, "lyrics.txt");
    textLoad(&credits, "credits.txt");
    mciSendStringA("open \"still_alive.mp3\" type mpegvideo alias bgm", NULL, 0, NULL);
    mciSendStringA("play bgm", NULL, 0, NULL);

    unsigned long long startTime = GetTickCount64();
    int imgIdx = -1, currLyrics = -1;
    int firstLyrics=0, lastLyrics=-1;
    int currCredits=-1;
    
    printf("\x1b[?25l%s%s\x1b[2J\x1b[H", bgColors[color], fgColors[color]);
    fflush(stdout);

    signal(SIGINT, handleExit);

    while(running) {
        
        float elapsed = (GetTickCount64() - startTime) / (float)1000;
        if(elapsed > imgTimes[imgtidx].timestamp && imgtidx < IMGTCOUNT) {
            imgIdx = imgTimes[imgtidx].imgIdx;
            imgtidx++;
        } 
        if(currLyrics+1 < lyrics.count && elapsed >= lyrics.text[currLyrics + 1].start) {
            currLyrics++;
        }
        if(currCredits+1 < credits.count && elapsed >= credits.text[currCredits+1].start) {
            currCredits++;
        }
        GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi);
        sc.width = csbi.srWindow.Right - csbi.srWindow.Left + 1; 
        sc.height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
        if(prevW != sc.width || prevH != sc.height) {
            sc.buff = realloc(sc.buff, sizeof(char) * (sc.width+1) * sc.height); 
        }
        int pX = 2, pY = 1;
        if(lockRatio) {
            float targetRatio = 8 / 3;
            int availW = sc.width - 2*pX;
            int availH = sc.height - 2*pY;
            if((float)availW / availH > targetRatio) {
                int fitW = (int)(availH * targetRatio);
                pX = (sc.width - fitW) / 2;
            } else {
                int fitH = (int)(availW / targetRatio);
                pY = (sc.height - fitH) / 2;
            }
        }
        // borders
        for(int i=0; i<sc.height; i++) {
            for(int j=0; j<=sc.width; j++) {
                char in = ' ';
                // vertical divider logic
                if((
                    (j == pX && i >= pY && i <= sc.height-1-pY)
                || (j == sc.width/2-1 && i >= pY && i <= sc.height-1-pY)
                || (j == sc.width/2+1 && i >= pY && i <= sc.height/2)
                || (j == sc.width-pX-1 && i >= pY && i <= sc.height/2)
                )
                && i&1
                ) in = '|';
                // horizontal divider logic
                if((i == pY && j >= pX && j <= sc.width-1-pX && j != sc.width/2)
                || (i == sc.height-1-pY && j >=pX && j <= sc.width/2-1)
                || (i == sc.height/2 && j >= sc.width/2+1 && j<= sc.width-1-pX)
                ) in = '-';
                if(j == sc.width) in = '\n';
                sc.buff[i * (sc.width+1) + j] = in;
            }
        }
        
        int cursorX = pX + 2, cursorY = pY + 2;
        
        if(currLyrics >= 0) {
            int startX = pX + 2;
            int startY = pY + 2;
            int maxW = (sc.width/2-1) - startX - 1;
            int maxY = sc.height - 1 - pY;

            if(strcmp(lyrics.text[currLyrics].content, "/cls") == 0) {
                firstLyrics = currLyrics + 1;
            }

            cursorX = startX;
            cursorY = startY;
            for(int i = firstLyrics; i <= currLyrics; i++) {
                int row = startY + (i - firstLyrics);
                if(row >= maxY) break;

                Text *cur = &lyrics.text[i];
                int len = strlen(cur->content);
                if(len == 0) {
                    cursorX = startX;
                    cursorY = (row + 1 < maxY) ? row + 1 : row;
                    continue;
                }

                int showLen = len;
                if(i == currLyrics && cur->end > cur->start) {
                    float t = (elapsed - cur->start) / (cur->end - cur->start);
                    if(t < 0.0f) t = 0.0f;
                    if(t > 1.0f) t = 1.0f;
                    showLen = (int)(len * t);
                }

                for(int j = 0; j < showLen && j < maxW; j++) {
                    sc.buff[row * (sc.width + 1) + (startX + j)] = cur->content[j];
                }

                int drawn = (showLen < maxW) ? showLen : maxW;
                cursorX = startX + drawn;
                cursorY = row;
                if(showLen == len && row + 1 < maxY) {
                    cursorX = startX;
                    cursorY = row + 1;
                }
            }
        }
        int startX = sc.width/2 + 3;
        int startY = sc.height/2 - 2;
        int cursorX_2 = startX, cursorY_2 = startY;

        if(currCredits >= 0) {
            int maxW = (sc.width - pX - 1) - startX - 1; 
            for(int i = currCredits; i >= 0; i--) {
                int row = startY - (currCredits - i);
                if(row <= pY + 1) break;

                Text *cur = &credits.text[i];
                int len = strlen(cur->content);
                int showLen = len;
                if(i == currCredits && cur->end > cur->start) {
                    float t = (elapsed - cur->start) / (cur->end - cur->start);
                    if(t < 0.0f) t = 0.0f;
                    if(t > 1.0f) t = 1.0f;
                    showLen = (int)(len * t);
                }
                for(int j = 0; j < showLen && j < maxW; j++) {
                    sc.buff[row * (sc.width + 1) + (startX + j)] = cur->content[j];
                    if(i == currCredits) cursorX_2 = startX + j + 1;
                }
               
            }
        }


        if(imgIdx >= 0) {
            Image *cur = &ia.image[imgIdx];
            int boxH = sc.height/2+1, boxW = sc.width/2+1;
            int startX = boxW + (boxW - cur->width)/2 - pX/2-1;
            int startY = boxH + (boxH - cur->height)/2 - pY/2-1;
            for(int i=0; i<cur->height; i++) {
                int j=0;
                int idx = (startY+i) * (sc.width+1) + (startX+j);
                while(idx >= 0 && idx < sc.height*(sc.width+1) && cur->lines[i][j] != '\0') {
                    char *curscreen = &sc.buff[idx];
                    if(*curscreen == '\n') break;
                    if(startY+i < boxH || startY+i > sc.height-pY-1 
                        || startX+j < boxW || startX+j > sc.width-pX-1) {
                        j++; idx++; continue;
                    }
                    *curscreen = cur->lines[i][j];
                    j++; idx++;
                    
                }
            } 
        }
        
        prevW = sc.width; prevH = sc.height;
        char cursor = ((int)(elapsed * 2) & 1 ? '_' : ' ');
        char cursor2 = ((int)(elapsed * 2) & 1 ? ' ' : '_');
        sc.buff[cursorY * (sc.width+1) + cursorX] = cursor;
        sc.buff[cursorY_2 * (sc.width+1) + cursorX_2] = cursor2;
        printf("\033[H");
        fwrite(sc.buff, sizeof(char), ((sc.width+1)*sc.height)- 1, stdout);
        fflush(stdout);
        // printf("\x1b[%d;%dH%c", cursorY, cursorX, cursor);
        Sleep(16);
    }
    mciSendStringA("close bgm", NULL, 0, NULL);
    printf("\x1b[?25h\x1b[0m\x1b[2J\x1b[H"); fflush(stdout);
}