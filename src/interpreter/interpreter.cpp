#include <interpreter.h>

int main(int argc, char **argv)
{
    int global_ret = LINKED_SUCCESS;
    if (argc < 2)
    {
        cmd_print_help();
        return 0;
    }
    if (argc < 3)
    {
        cmd_print_help();
        return 0;
    }
    FILE *input_file = fopen(argv[1], "r");
    FILE *output_file = fopen(argv[2], "w+");
    if (input_file == 0)
    {
        cout << "Failed to open input file:" << argv[2] << endl;
        return 0;
    }
    if (output_file == 0)
    {
        cout << "Failed to open output file:" << argv[2] << endl;
    }
    fseek(input_file, 0, SEEK_SET);
    fseek(input_file, 0, SEEK_END);
    int input_file_length = ftell(input_file);
    fseek(input_file, 0, SEEK_SET);
    byte *input_buffer = (byte *)malloc(sizeof(byte) * input_file_length);
    fread(input_buffer, sizeof(byte), input_file_length, input_file);
    cout << "File read:" << input_file_length << endl;

    Element root;
    root.text = ((char *)input_buffer);
    parse(&root);
    print_elements(&root);
        interpreter_leave : return global_ret;
}