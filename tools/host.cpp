// SPDX-License-Identifier: GPL-3.0-only
#include "shell.hpp"
#include <iostream>
#include <string>
static void output(const char* s){std::cout<<s;}
int main(){std::string line;std::cout<<"Lyra/OS host console\nlyra$ ";while(std::getline(std::cin,line)){lyra::execute(line.c_str(),output);std::cout<<"lyra$ ";}}
