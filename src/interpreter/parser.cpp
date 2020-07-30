#include <parser.h>
#define VERBOSE 0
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
    if (root->text.size() > 4 && root->text[0] == 'f' && root->text[1] == 'u' && root->text[2] == 'n' && root->text[3] == 'c')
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
            string arguments = root->text.substr(0, 1+next_index);
            root->childs.insert(root->childs.begin(), new Element(root));
            root->text.erase(0, 1+next_index);
            root->childs[0]->text = arguments;

            //Push code block
            string code_block = root->text.substr(1, root->text.size()-2);
            root->childs.push_back(new Element(root));
            root->text.erase(root->text.size());
            root->childs.back()->text = code_block;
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
                string block_text = root->text.substr(cur_index, 1 + next_index - cur_index);
                root->text.erase(cur_index, 1 + next_index - cur_index);
                iindex = -1;
                jindex = -1;
                for (int i = cur_index; i > 4; i--)
                {
                    if (root->text[i] == ')')
                    {
                        jindex = i;
                    }
                    if (root->text[i - 3] == 'f' &&
                        root->text[i - 2] == 'u' &&
                        root->text[i - 1] == 'n' &&
                        root->text[i] == 'c')
                    {
                        iindex = i - 3;
                        break;
                    }
                }
                if (iindex != -1 && jindex != -1)
                {
                    root->childs.insert(root->childs.begin(), new Element(root));
                    root->childs[0]->text = root->text.substr(iindex, 1 + jindex - iindex) + block_text;
                    root->text.erase(iindex, jindex - iindex);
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
            if (root->text.find_first_of('}', cur_index) != -1)
            {
                LINKED_LOG(LINKED_ERROR_NO_MATCH, "unexpected \'}\'");
                return LINKED_ERROR_NO_MATCH;
            }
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
            if (root->text[i] == ';' || root->text[i] == '\n')
            {
                string statement_block = root->text.substr(i + 1, jindex - (i + 1));
                root->text.erase(i + 1, 1 + jindex - (i + 1));
                root->childs.push_back(new Element(root));
                root->childs.back()->text = statement_block;
#if (VERBOSE == 0)
                cout << "depth:" << root->childs.back()->depth << " no." << root->childs.size() << "\t" << root->childs.back()->text << endl;
#endif
                flag = true;
                break;
            }
        }
        if (flag == false)
        {
            string statement_block = root->text.substr(0, jindex);
            root->text.erase(0, 1 + jindex);
            root->childs.push_back(new Element(root));
            root->childs.back()->text = statement_block;
            if (root->childs.back()->text[0] == '\n')
                root->childs.back()->text.erase(0, 1);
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