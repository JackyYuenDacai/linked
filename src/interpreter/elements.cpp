#include<elements.h>
#include<algorithm>
Element::Element(Element* parent){
    this->depth = parent->depth+1;
}
Element::Element(){
    this->depth = 0;
    this->type = 0;
    this->priority = 0;
}
Element* Element::detachTextToChild(Element* parent,int pos,int start_index, int end_index){
    string content = parent->text.substr(start_index,end_index-start_index);
    char chars[] = "\n\t\r";
    for (unsigned int i = 0; i < strlen(chars); ++i)
    {
        content.erase (std::remove(content.begin(), content.end(), chars[i]), content.end());
    }
    parent->text.erase(start_index,end_index-start_index);
    parent->childs.insert(parent->childs.begin()+pos,new Element(parent));
    parent->childs[pos]->text=content;
    return parent->childs[pos];
}