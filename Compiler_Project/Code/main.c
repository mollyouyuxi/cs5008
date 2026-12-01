#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

#include "string.c"
#include "lexer.c"
#include "symbol_table.c"
#include "parser.c"
#include "stack_machine.c"
#include "codegen.c"


typedef struct Options{
    const char *out_file_name;
    const char *in_file_name;
} Options;

void print_usage(const char *program_name)
{
	printf("Usage: %s input_file.jive [-o output_file.asm]\n", program_name);
}

int main(int arg_count, const char **args)
{
	//
	// Parse command line arguments
	//
	
	Options options = {
		.out_file_name = "../build/output.asm", // Default output file name
		.in_file_name  = NULL,
	};
	
	int arg_index = 0;
	const char *program_name = args[arg_index++];
	
	while (arg_index < arg_count)
	{
		const char *arg = args[arg_index++];
		if (strcmp(arg, "-o") == 0) // Set output file name
		{
			if (arg_index < arg_count)
			{
				options.out_file_name = args[arg_index++];
			}
			else
			{
				printf("ERROR: Missing output file name after -o flag.\n");
				return 1; // Exit with error
			}
		}
		else if (options.in_file_name == NULL) // If no flag, set input file name
		{
			options.in_file_name = arg;
		}
		else
		{
			printf("WARNING: Unrecognized command line argument %s\n", arg);
		}
	}
	
	if (options.in_file_name == NULL)
	{
		printf("ERROR: No input file supplied.\n");
		print_usage(program_name);
		return 1; // Exit with error
	}
	
	//
	// Step 1 of compilation: Lexical Analysis
	//
	String source = readFile(options.in_file_name);
	Token_Array tokens = Tokenize(source, options.in_file_name);
	
	bool test_lexer = true;
	if (test_lexer)
	{
		printf("Lexer output:\n");
		Print_Token_Array(&tokens);
        printf("\n");
	}
	
	//
	// Step 2 of compilation: Parsing tokens into an Abstract Syntax Tree (AST)
	//
	
	Parse_Result parse_result = parse_Program(tokens);
	if (!parse_result.success)
	{
		printf("ERROR: Failed to parse.\n");
		return 1; // Exit with error
	}
	
	bool test_parser = true;
	if (test_parser)
	{
		printf("Parser output:\n");
		print_ast(parse_result.ast);
	}
	
	//
	// Step 3 of compilation: Generate asm code by traversing AST
	//
	
	FILE *out_file = fopen(options.out_file_name, "w");
	if (!out_file)
	{
		printf("ERROR: Could not open %s for writing.\n", options.out_file_name);
		return 1; // Exit with error
	}

	//
	// Step 4 of compilation: Stack Machine Instructions Generation
	//
	SM_Instr_List sm_program = generate_Stack_Machine_Instr(parse_result.ast);

	if (sm_program.count == 0) {
		printf("ERROR: Failed to generate stack machine instructions.\n");
		free(sm_program.items);
		fclose(out_file);
		return 1;
	}

	bool test_sm = true;
	if (test_sm) {
		printf("\nStack Machine output:\n");
		Print_SM_Instr_List(&sm_program);
	}

	// Step 5 of compilation: Assembly Code Generation
	//

	//bool test_asm = generate_asm(parse_result.ast, out_file);
	bool test_asm = generate_asm(sm_program, out_file);
	free(sm_program.items);
	if(test_asm == false){
        printf("ERROR: Failed to generate asm instruction.\n");
        fclose(out_file);
        return 1;
    }
	fclose(out_file);
	
	return 0; // Exit with success
}
