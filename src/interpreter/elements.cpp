#include<elements.h>
Element::Element(Element* parent){
    this->depth = parent->depth+1;
}
Element::Element(){
    this->depth = 0;
    this->type = 0;
    this->priority = 0;
}