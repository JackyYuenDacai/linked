#ifndef ELEMENTS_H
#define ELEMENTS_H
//Tree and List
#include<vector>
#include<string>
using namespace std;
class Element{

    public:
	int depth;
	int type;
	int priority;
    Element(Element* parent);
	Element();

    /*
        What elements represent?
        It represent values, constant, operators, statements, functions
        priority    name    	id
		0			root		0
		1			functions	1
		2			statements	2
		3			operators	3
		4			constant	4
		4			values		5
    */
   string text;
   vector<Element*> childs;
   static Element* detachTextToChild(Element* parent,int pos,int start_index, int end_index);

};
#endif