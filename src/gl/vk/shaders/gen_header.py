#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# gen_header.py <input_file> <output_file>
# Generates a C header file from a given GLSL shader file.

import sys
import os

def get_define_symbol(file_in):
    """
    Generates a C-style macro definition name based on the input file name.

    The macro definition name is based on the input file name, with dots replaced by underscores
    and prefixed with 'AP_VK_'.

    Args:
        file_in (str): The path to the input file.

    Returns:
        str: The generated macro definition name.
    """

    file_in = os.path.basename(file_in)
    return f'AP_VK_{file_in.replace(".", "_").replace("/", "_").upper()}'

def main(file_in, file_out):
    """
    Generates a C header file from a given shader file.

    This function reads a shader file, processes its content, and writes it to a new header file.
    The header file will contain a header guard and a macro definition for the shader content.

    Args:
        file (str): The path to the shader file to be processed.

    The generated header file will have the same name as the input file, but with a ".h" extension.
    The macro definition will be named based on the input file name, with dots replaced by underscores
    and prefixed with 'AP_VK_'.

    Example:
        If the input file is 'shader.vert', the output file will be 'shader_vert.h' and the macro
        definition will be 'AP_VK_SHADER_VERT'.
    """

    # Define the header guard and macro definition names
    define_symbol = get_define_symbol(file_in)
    header_guard = f'{define_symbol}_H'

    # Open the input and output files
    with open(file_in, 'r') as shader_file:
        with open(file_out, 'w') as header_file:

            # Write the header guard and macro definition to the output file
            print(f'#ifndef {header_guard}', file=header_file)
            print(f'#define {header_guard}', file=header_file)
            print(f'#define {define_symbol} \\', file=header_file)

            # Process the shader file content
            lines = [line for line in shader_file if len(line.strip()) and not line.strip().startswith('//')]
            for i, line in enumerate(lines):
                # #version directive is treated as a special case
                if line.strip().startswith('#version'):
                    line = line.strip() + '\\n'

                # last line
                if i == len(lines) - 1:
                    print(f'"{line.strip()}"', file=header_file)
                else:
                    print(f'"{line.strip()}" \\', file=header_file)

            # Close the header guard
            print(f"#endif // {header_guard}", file=header_file)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Usage: gen_header.py <input_file> <output_file>")
        sys.exit(1)
    shader_file = sys.argv[1]
    header_file = sys.argv[2]
    main(shader_file, header_file)
