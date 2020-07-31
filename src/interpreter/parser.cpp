#include <parser.h>
#define VERBOSE 0
void clear_string(string *str)
{
    //clear head
    for (int i = 0; i < str->size(); i++)
    {
        if (str->front() == '\n' ||
            str->front() == '\t' ||
            str->front() == '\r' ||
            str->front() == ' ')
        {
            str->erase(0, 1);
            continue;
        }
        break;
    }

    //clear tail
    for (int i = 0; i < str->size(); i++)
    {
        if (str->back() == '\n' ||
            str->back() == '\t' ||
            str->back() == '\r' ||
            str->back() == ' ')
        {
            str->erase(str->size() - 1, 1);
            continue;
        }
        break;
    }
}
int matched_string(string str, char *c)
{
    int clen = strlen(c);
    int ret = -1;
    if (str.size() >= clen)
    {
        for (int i = 0; i < str.size() - clen; i++)
        {
            bool matched = true;
            for (int j = 0; j < clen; j++)
            {
                if (str[i + j] != c[j])
                {
                    matched = false;
                }
            }
            if (matched)
            {
                ret = i;
                return ret;
            }
        }
    }
    return ret;
}
int parse(Element *root)
{
    /*
    Find blanket first {}
    And then if have parameter list
    And then \n and ;
    */
    int cur_index = 0;
    int next_index = 0;
    int iindex = 0;
    int jindex = 0;
    clear_string(&root->text);
    if (matched_string(root->text, "func") == 0 && root->depth >= 1)
    {
        int next_index = root->text.find_first_of(')');
        if (next_index == -1)
        {
            LINKED_LOG(LINKED_ERROR_NO_MATCH, "no matched \')\'");
            return LINKED_ERROR_NO_MATCH;
        }
        else
        {
            //Push argument list
            Element::detachTextToChild(root, 0, 0, 1 + next_index);
            //Push code block
            Element::detachTextToChild(root, 1, 0, root->text.size());
            parse(root->childs.back());
        }
        return LINKED_SUCCESS;
    }
    else if (matched_string(root->text, "struct") == 0 && root->depth >= 1)
    {
        int next_index = root->text.find_first_of('{');
        next_index -= 1;
        if (next_index == -1)
        {
            LINKED_LOG(LINKED_ERROR_NO_MATCH, "no matched \'{\'");
            return LINKED_ERROR_NO_MATCH;
        }
        else
        {

            //Push argument list
            cout << "mat:\t" << root->text.substr(0, 1 + next_index) << endl;
            Element::detachTextToChild(root, 0, 0, 1 + next_index);

            //Push code block
            Element::detachTextToChild(root, 1, 0, root->text.size());
            parse(root->childs.back());
        }
        return LINKED_SUCCESS;
    }
    else if (matched_string(root->text, "while") == 0 && root->depth >= 1)
    {
        int next_index = root->text.find_first_of(')');
        if (next_index == -1)
        {

            LINKED_LOG(LINKED_ERROR_NO_MATCH, "no matched \')\'");
            return LINKED_ERROR_NO_MATCH;
        }
        else
        {
            //Push argument list
            Element::detachTextToChild(root, 0, 0, 1 + next_index);

            //Push code block
            Element::detachTextToChild(root, 1, 0, root->text.size());
            parse(root->childs.back());
        }
        return LINKED_SUCCESS;
    }
    else if (matched_string(root->text, "for") == 0 && root->depth >= 1)
    {
        int next_index = root->text.find_first_of(')');
        if (next_index == -1)
        {

            LINKED_LOG(LINKED_ERROR_NO_MATCH, "no matched \')\'");
            return LINKED_ERROR_NO_MATCH;
        }
        else
        {
            //Push argument list
            Element::detachTextToChild(root, 0, 0, 1 + next_index);

            //Push code block
            Element::detachTextToChild(root, 1, 0, root->text.size());
            parse(root->childs.back());
        }
        return LINKED_SUCCESS;
    }
    else
        while ((cur_index = root->text.find_first_of('{')) != -1)
        {
            if (cur_index != -1)
            {
                next_index = root->text.find_first_of('}', cur_index);
                string block_text = root->text.substr(cur_index + 1, -1 + next_index - cur_index);
                root->text.erase(cur_index, 1 + next_index - cur_index);
                iindex = -1;
                jindex = -1;
                for (int i = cur_index; i > 0; i--)
                {
                    if (root->text[i] == ')')
                    {
                        jindex = i;
                    }
                    if (i >= 3)
                        if (root->text[i - 3] == 'f' &&
                            root->text[i - 2] == 'u' &&
                            root->text[i - 1] == 'n' &&
                            root->text[i] == 'c')
                        {
                            iindex = i - 3;
                            break;
                        }
                    if (i >= 2)
                        if (root->text[i - 2] == 'f' &&
                            root->text[i - 1] == 'o' &&
                            root->text[i - 0] == 'r')
                        {
                            iindex = i - 2;
                            break;
                        }
                    if (i >= 5)
                        if (root->text[i - 5] == 's' &&
                            root->text[i - 4] == 't' &&
                            root->text[i - 3] == 'r' &&
                            root->text[i - 2] == 'u' &&
                            root->text[i - 1] == 'c' &&
                            root->text[i - 0] == 't')
                        {
                            iindex = i - 5;
                            break;
                        }
                }
                if (iindex != -1 && jindex != -1)
                {
                    if (root->text.find_first_of("func", iindex) == 0 ||
                        root->text.find_first_of("struct", iindex) == 0)
                    {
                        root->childs.insert(root->childs.begin(), new Element(root));
                        root->childs[0]->text = root->text.substr(iindex, 1 + jindex - iindex) + block_text;
                        root->text.erase(iindex, jindex - iindex);
                    }
                    else
                    {
                        root->childs.push_back(new Element(root));
                        root->childs.back()->text = root->text.substr(iindex, 1 + jindex - iindex) + block_text;
                        root->text.erase(iindex, jindex - iindex);
                    }
                }
                else
                {
                    root->childs.insert(root->childs.begin(), new Element(root));
                    root->childs[0]->text = block_text;
                }
#if (VERBOSE == 0)
                cout << root->childs[0]->text << endl;
#endif
                parse(root->childs[0]);
            }
            /*
            if (root->text.find_first_of('}', cur_index) != -1)
            {
                #if (VERBOSE == 0)
                cout<<root->text<<endl;
                #endif
                LINKED_LOG(LINKED_ERROR_NO_MATCH, "unexpected \'}\'");
                return LINKED_ERROR_NO_MATCH;
            }*/
        }
    if (root->text.find_first_of('}') != -1)
    {
        LINKED_LOG(LINKED_ERROR_NO_MATCH, "unexpected \'}\'");
        return LINKED_ERROR_NO_MATCH;
    }
    while ((jindex = root->text.find_first_of(';')) != -1)
    {
        bool flag;
        flag = false;
        for (int i = jindex - 1; i > 0; i--)
        {
            if (root->text[i] == ';' || root->text[i] == '\n' || root->text[i] == '\r')
            {
                Element::detachTextToChild(root, root->childs.size(), i + 1, jindex);

#if (VERBOSE == 0)
                cout << "depth:" << root->childs.back()->depth << " no." << root->childs.size() << "\t" << root->childs.back()->text << endl;
#endif
                flag = true;
                break;
            }
        }
        if (flag == false)
        {
            Element::detachTextToChild(root, root->childs.size(), 0, 1 + jindex);

#if (VERBOSE == 0)
            cout << "depth:" << root->childs.back()->depth << " no." << root->childs.size() << "\t" << root->childs.back()->text << endl;
#endif
            flag = true;
        }
    }
    if (root->text.size() > 0)
    {
        return LINKED_ERROR_NOT_EXPECTED;
    }
    return LINKED_SUCCESS;
}

void print_elements(Element *root)
{
    if (root->childs.size() <= 0)
    {
        for (int i = 0; i < root->depth; i++)
            cout << "->";
        cout << root->text << endl;
    }
    else
    {
        for (int i = 0; i < root->depth; i++)
            cout << "->";
        cout << root->text << endl;
        for (int i = 0; i < root->childs.size(); i++)
        {
            print_elements(root->childs[i]);
        }
    }
}