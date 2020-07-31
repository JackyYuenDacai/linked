#ifndef PARSER_H
#define PARSER_H
#include<elements.h>
#include<log.h>
#include<iostream>
using namespace std;
int parse(Element* root);
int matched_string(string str,char*c);
void print_elements(Element*root);
void clear_string(string*str);
#endif