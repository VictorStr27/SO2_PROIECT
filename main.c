#include <stdio.h>
#include <ncurses.h>
#include <panel.h>


int main(void){ 
    int x = 5, y = 5;
    int max_x, max_y;
    int cur_y, cur_x;
    initscr();
    keypad(stdscr, TRUE);
    noecho();
    int doom = 0;
    while(doom != 'q'){
        getmaxyx(stdscr, max_y, max_x);
        getyx(stdscr, cur_y, cur_x);
        clear();
        //mvprintw(0, 0, "press one of the arrow keys to move");
        move(0,0);
        printw("press one of the arrow keys to move");
       // mvprintw(y,x, "0");
        move(y,x);
        printw("0");
        refresh();

        doom = getch();
        if(doom == KEY_UP && y > 1){
           y--;
        }
        else if(doom == KEY_DOWN && y < max_y -1){
            y++;
        }
        else if(doom == KEY_LEFT && x > 0){
            x--;
        }
        else if(doom == KEY_RIGHT && x < max_x - 1){
            x++;
        }
    }

    endwin();
    return 0;
}