// SPDX-License-Identifier: GPL-3.0-only
#include "touch_console.hpp"
#include "shell.hpp"
#include <cstring>
namespace lyra {
namespace {
constexpr Key keys[]={
#define K(col,row,c,s) {col*24,160+row*30,24,30,c,s}
K(0,0,'Q',"Q"),K(1,0,'W',"W"),K(2,0,'E',"E"),K(3,0,'R',"R"),K(4,0,'T',"T"),K(5,0,'Y',"Y"),K(6,0,'U',"U"),K(7,0,'I',"I"),K(8,0,'O',"O"),K(9,0,'P',"P"),
K(0,1,'A',"A"),K(1,1,'S',"S"),K(2,1,'D',"D"),K(3,1,'F',"F"),K(4,1,'G',"G"),K(5,1,'H',"H"),K(6,1,'J',"J"),K(7,1,'K',"K"),K(8,1,'L',"L"),K(9,1,'-',"-"),
K(0,2,'Z',"Z"),K(1,2,'X',"X"),K(2,2,'C',"C"),K(3,2,'V',"V"),K(4,2,'B',"B"),K(5,2,'N',"N"),K(6,2,'M',"M"),K(7,2,'+',"+"),K(8,2,'*',"*"),K(9,2,'/',"/"),
K(0,3,'1',"1"),K(1,3,'2',"2"),K(2,3,'3',"3"),K(3,3,'4',"4"),K(4,3,'5',"5"),K(5,3,'6',"6"),K(6,3,'7',"7"),K(7,3,'8',"8"),K(8,3,'9',"9"),K(9,3,'0',"0"),
#undef K
{0,280,72,40,' ',"SPACE"},{72,280,48,40,1,"SYM"},{120,280,48,40,8,"DEL"},{168,280,72,40,13,"ENTER"}
};
constexpr Key symbols[]={
#define K(col,row,c,s) {col*24,160+row*30,24,30,c,s}
K(0,0,':',":"),K(1,0,'#',"#"),K(2,0,'$',"$"),K(3,0,'%',"%"),K(4,0,'=',"="),K(5,0,'<',"<"),K(6,0,'>',">"),K(7,0,',',","),K(8,0,'?',"?"),K(9,0,'!',"!"),
K(0,1,'1',"1"),K(1,1,'2',"2"),K(2,1,'3',"3"),K(3,1,'4',"4"),K(4,1,'5',"5"),K(5,1,'6',"6"),K(6,1,'7',"7"),K(7,1,'8',"8"),K(8,1,'9',"9"),K(9,1,'0',"0"),
K(0,2,'+',"+"),K(1,2,'-',"-"),K(2,2,'*',"*"),K(3,2,'/',"/"),K(4,2,'.',"."),K(5,2,'_',"_"),K(6,2,'(',"("),K(7,2,')',")"),
#undef K
{0,280,72,40,' ',"SPACE"},{72,280,48,40,1,"ABC"},{120,280,48,40,8,"DEL"},{168,280,72,40,13,"ENTER"}
};
}
const Key* touch_keys(unsigned& n,bool symbol_mode){if(symbol_mode){n=sizeof symbols/sizeof symbols[0];return symbols;}n=sizeof keys/sizeof keys[0];return keys;}
TouchConsole* TouchConsole::active_=nullptr;
void TouchConsole::newline(){
    for(unsigned i=0;i<console_rows-1;++i)std::memcpy(lines_[i],lines_[i+1],console_columns+1);
    lines_[console_rows-1][0]=0;cursor_=0;
}
void TouchConsole::append(const char* s){
    for(;s&&*s;++s){
        if(*s=='\r')continue;
        if(*s=='\n'){newline();continue;}
        if(*s<32||*s>126)continue;
        if(cursor_==console_columns)newline();
        auto& line=lines_[console_rows-1];line[cursor_++]=*s;line[cursor_]=0;
    }
}
void TouchConsole::output(const char* s){if(active_)active_->append(s);}
bool TouchConsole::tap(TouchPoint p){
    unsigned n;auto keys=touch_keys(n,symbols_);
    for(unsigned i=0;i<n;++i){auto k=keys[i];
        if(p.x<k.x||p.y<k.y||p.x>=k.x+k.w||p.y>=k.y+k.h)continue;
        if(k.value==1){symbols_=!symbols_;}
        else if(k.value==8){if(length_)input_[--length_]=0;}
        else if(k.value==13){
            if(!length_&&!pilot_.waiting())return false;
            append("> ");append(input_);newline();
            // CALIBRATE is intentionally kept in the desktop tile / UART.
            if(!pilot_.active()&&!std::strcmp(input_,"CALIBRATE"))append("USE HOME CALIBRATE\n");
            else{active_=this;if(!pilot_.submit(input_,output))execute(input_,output);active_=nullptr;}
            length_=0;input_[0]=0;
        }else if(length_<sizeof input_-1){input_[length_++]=k.value;input_[length_]=0;}
        return true;
    }
    return false;
}
}
