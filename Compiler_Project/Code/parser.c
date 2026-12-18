typedef enum AST_Kind {
    AST_NONE,

    AST_PROGRAM,
    AST_FN,
    AST_RETURN,
    AST_INTEGER,
    AST_STRING,
    AST_BINOP,
    AST_TYPE,
    AST_LET,
    AST_SET,
    AST_IDENT,
    AST_PARAM,
    AST_CALL,
    AST_CALL_STMT,
    AST_IF,
    AST_WHILE
} AST_Kind;

const char *ast_kind_as_cstr(AST_Kind kind)
{
	switch (kind)
	{
	case AST_NONE:    return "NONE (ERROR!)";
	case AST_PROGRAM: return "PROGRAM";
	case AST_FN:      return "FN";
	case AST_TYPE:    return "TYPE";
	case AST_RETURN:  return "RETURN";
	case AST_INTEGER: return "INTEGER";
    case AST_STRING: return "STRING";
    case AST_BINOP: return "BINOP";
    case AST_LET: return "LET";
    case AST_SET: return "SET";
    case AST_IDENT: return "IDENTIFIER";
    case AST_PARAM: return "PARAMETER";
    case AST_CALL: return "CALL";
    case AST_CALL_STMT: return "CALL_STATEMENT";
    case AST_IF: return "IF";
    case AST_WHILE: return "WHILE";
	default: return "UNKNOWN (ERROR!)";
	}
}

typedef struct AST_Node AST_Node;

// Holds a sequence of AST Node 
typedef struct AST_List{
    long count;
    AST_Node *head;
    AST_Node *tail;
} AST_List;

typedef struct AST_Fn_Data{
    String name;
    AST_List param;
    Type return_type;
    AST_List body; 
    int local_var_count;
} AST_Fn_Data;

typedef struct AST_Binop_Data{
    AST_Node *lhs;
    AST_Node *rhs;
    Token_Kind operator;
}AST_Binop_Data;

typedef struct AST_Let_Data{
    String name;
    Type type;
    Loc loc;
    AST_Node *initializer;
    int var_slot;
}AST_Let_Data;

typedef struct AST_Set_Data{
    String name;
    Loc loc;
    AST_Node *value;
    int var_slot;
}AST_Set_Data;

typedef struct AST_Ident_Data{
    String name;
    Loc loc;
    int var_slot;
}AST_Ident_Data;

typedef struct AST_Param_Data{
    String name;
    Type type;
    Loc loc;
    int var_slot;
} AST_Param_Data;

typedef struct AST_Call_Data{
    String name;
    Loc loc;
    AST_List args;
    Type return_type;
} AST_Call_Data;

// Store the condition and statements inside the if body
typedef struct AST_IF_Data{
    AST_Node *cond;
    AST_List cond_Body;
} AST_IF_Data;

// Store the condition and statements inside the while body
typedef struct AST_WHILE_Data{
    AST_Node *cond;
    AST_List cond_Body;
} AST_WHILE_Data;

struct AST_Node{
    AST_Node *prev;
    AST_Node *next;
    AST_Kind kind;
    Type expr_type;

    union{
        AST_Fn_Data fn;
        AST_Binop_Data binop;
        AST_List program;
        long int_value;
        String string_value;
        AST_Node *return_expr;
        AST_Let_Data let;
        AST_Set_Data set;
        AST_Ident_Data ident;
        AST_Param_Data param;
        AST_Call_Data call;
        AST_Node *call_expr; // Owned by AST_CALL_STMT; its result is discarded.
        AST_IF_Data if_stmt;
        AST_WHILE_Data while_stmt;
    };
};

typedef struct Parser{
    Token_Array token_arr;
    long token_index;
    bool error_flag;

    AST_List *fns;
    // Keep the current function for recursive calls
    AST_Node *current_fn;
    Symbol_Table symbols;
    int next_var_slot;
} Parser;

typedef struct Parse_Result{
    AST_Node *ast;
    bool success;
} Parse_Result;

Token* Parser_Peek(Parser *parser, int offset){
    long peek_index = parser->token_index + offset;
    if (parser->token_arr.count <= peek_index){
        Token *Token_EOF = &parser->token_arr.items[parser->token_arr.count - 1];
        return Token_EOF;
    }
    return &parser->token_arr.items[peek_index];
}


void parser_Error(Parser *parser, Token *actual, const char* msg){
    fprintf(stderr, "%s:%ld:%d: %s", actual->loc.file_name,
            actual->loc.line, actual->loc.col, msg);
    parser->error_flag = true;

}

Token* Parser_Expect_Token(Parser *parser, Token_Kind expect_Kind){
    Token* cur_Token = Parser_Peek(parser, 0);
    if(cur_Token->token_kind != expect_Kind){
        parser_Error(parser, cur_Token, "Unexpected Token.\n");
        printf("Expected token kind: ");
        Print_Token_Kind(expect_Kind);
        printf(", got: ");
        Print_Token_Kind(cur_Token->token_kind);
        printf(".\n");
        return cur_Token;
    }
    parser->token_index++;
    return cur_Token;
}

Token* Parser_Expect_Keyword(Parser *parser, Keyword keyword){
    Token *actual = Parser_Expect_Token(parser, TOKEN_KEYWORD);
    if (parser->error_flag) {
        return actual;
    }
    if(actual->token_data.keyword != keyword){
        parser_Error(parser, actual, "Error: Keyword Unmatched\n");
        fprintf(stderr, "Expected keyword: %s, got: %s\n",
                Keyword_Name(keyword), Keyword_Name(actual->token_data.keyword));
        return actual;
    }
    return actual;
}

AST_Node* Make_AST_Node(AST_Kind kind){
    AST_Node *node = calloc(1, sizeof(AST_Node));
    if (node == NULL){
        fprintf(stderr, "Fail to allocate memory for AST_Node\n");
        exit(1);
    }
    node->kind= kind;
    return node;
}

void AST_List_Append(AST_List *list, AST_Node *node){
    if(list->count == 0){
        list->head = node;
        list->tail = node;
    }else{
        AST_Node *old_tail = list->tail;
        old_tail->next = node;
        node->prev = old_tail;
        list->tail = node;
    }
    list->count++;
}

void Free_AST(AST_Node *node);

void Free_AST_List(AST_List *list){
    AST_Node *node = list->head;
    while (node != NULL){
        // Save the sibling pointer before freeing the current node.
        AST_Node *next = node->next;
        Free_AST(node);
        node = next;
    }
    *list = (AST_List){0};
}

// Frees node and its children
void Free_AST(AST_Node *node){
    if (node == NULL) return;

    switch (node->kind){
        case AST_PROGRAM:
            Free_AST_List(&node->program);
            break;
        case AST_FN:
            Free_AST_List(&node->fn.param);
            Free_AST_List(&node->fn.body);
            break;
        case AST_RETURN:
            Free_AST(node->return_expr);
            break;
        case AST_BINOP:
            Free_AST(node->binop.lhs);
            Free_AST(node->binop.rhs);
            break;
        case AST_LET:
            Free_AST(node->let.initializer);
            break;
        case AST_SET:
            Free_AST(node->set.value);
            break;
        case AST_CALL:
            Free_AST_List(&node->call.args);
            break;
        case AST_CALL_STMT:
            Free_AST(node->call_expr);
            break;
        case AST_PARAM:
        case AST_IDENT:
        case AST_TYPE:
        case AST_STRING:
        case AST_INTEGER:
        case AST_NONE:
            break;
        // Free both the condition and the body nodes
        case AST_IF:
            Free_AST(node->if_stmt.cond);
            Free_AST_List(&node->if_stmt.cond_Body);
            break;
        case AST_WHILE:
            Free_AST(node->while_stmt.cond);
            Free_AST_List(&node->while_stmt.cond_Body);
            break;            
    }
    free(node);
}

int get_Precedence(Token_Kind kind){
    switch(kind){

        case TOKEN_LOGICAL_OR:

            return 1;
        case TOKEN_LOGICAL_AND:  

            return 2;
        // All comparison operators have the same precedence
        case TOKEN_EQUAL:
        case TOKEN_NOT_EQUAL:
        case TOKEN_LESS:
        case TOKEN_LESS_EQUAL:
        case TOKEN_GREATER:
        case TOKEN_GREATER_EQUAL:
            return 3;
        case TOKEN_PLUS:
        case TOKEN_MINUS:
            return 4;
        case TOKEN_MULTIPLY:
        case TOKEN_DIVIDE:
        case TOKEN_MODULO:
            return 5;
        default:
            return -1;
    }
    
} 

// Helper method that lookup functions
AST_Node *lookup_function(Parser *parser, String name){
    // Recursive function calls 
    if(parser->current_fn != NULL 
        && String_Equals(parser->current_fn->fn.name, name)){
            return parser->current_fn;
        }


    for(AST_Node *fn = parser->fns->head;
        fn != NULL;
        fn = fn->next){
        if(String_Equals(fn->fn.name, name)){
            return fn;
        }
    }
    return NULL;
}

AST_Node *parse_Expr(Parser *parser, int min_prec);
AST_Node *parse_Call(Parser *parser, bool as_statement);

AST_Node* parse_Primary(Parser *parser){
    Token *token = Parser_Peek(parser, 0);
    if(token->token_kind == TOKEN_INTEGER){
        AST_Node *node = Make_AST_Node(AST_INTEGER);
        node->expr_type = TYPE_INT;
        node->int_value = token->token_data.value;
        parser->token_index++;
        return node;
    }else if(token->token_kind == TOKEN_STRING){
        AST_Node *node = Make_AST_Node(AST_STRING);
        node->string_value = token->source;
        node->expr_type = TYPE_STR;
        parser->token_index++;
        return node;
    }else if(token->token_kind == TOKEN_IDENT){
        if(Parser_Peek(parser, 1)->token_kind == TOKEN_OPEN_PAREN){
            return parse_Call(parser, false);
        }
        Symbol_Data *symbol = lookup_symbol(&parser->symbols, token->source);
        if(symbol == NULL){
            parser_Error(parser, token, "Variable has not been declared.\n");
            return Make_AST_Node(AST_NONE);
        }

        AST_Node *node = Make_AST_Node(AST_IDENT);
        node->expr_type = symbol->type;
        node->ident.name = token->source;
        node->ident.loc = token->loc;
        node->ident.var_slot = symbol->variable_slot;
        parser->token_index++;
        return node;
    }else if(token->token_kind == TOKEN_OPEN_PAREN){
        parser->token_index++;
        AST_Node *node = parse_Expr(parser, 0);
        if (parser->error_flag) return node;
        Parser_Expect_Token(parser, TOKEN_CLOSE_PAREN);
        return node;
    }else{
        parser_Error(parser, token, "Expected a number, string, identifier, or '('\n");
        return Make_AST_Node(AST_NONE);
    }
}

AST_Node *parse_Let(Parser *parser){
    Parser_Expect_Keyword(parser, KEYWORD_LET);
    if(parser->error_flag){
        return Make_AST_Node(AST_NONE);
    }
    AST_Node *result = Make_AST_Node(AST_LET);

    Token *name = Parser_Expect_Token(parser, TOKEN_IDENT);
    if(parser->error_flag) return result;
    result->let.name = name->source;
    result->let.loc = name->loc;

    // Check if this symbol name has been declared before.
    if(lookup_symbol(&parser->symbols, name->source) != NULL){
        parser_Error(parser, name, "Variable has already been declared in this scope.\n");
        return result;
    }

    Parser_Expect_Token(parser, TOKEN_COLON);
    if(parser->error_flag) return result;

    Token *type = Parser_Expect_Token(parser, TOKEN_TYPE);
    if(parser->error_flag) return result;
    result->let.type = type->token_data.type;

    // Initialization is optional;
    if(Parser_Peek(parser, 0)->token_kind == TOKEN_ASSIGN){
        parser->token_index++;
        result->let.initializer = parse_Expr(parser, 0);
        if(!parser->error_flag 
            && (result->let.type == TYPE_STR) != (result->let.initializer->expr_type == TYPE_STR)){
            parser_Error(parser, name, "Does not match variable type.\n");
        }
    }

    if(parser->error_flag) return result;

    int slot = parser->next_var_slot;

    Symbol_Data data = {
        .variable_slot = slot,
        .type = result->let.type,
        .loc = result->let.loc,
    };

    if (!insert_symbol(&parser->symbols, result->let.name, data)) {
        parser_Error(parser, name,
                    "Variable has already been declared in this scope.\n");
        return result;
    }

    result->let.var_slot = slot;
    parser->next_var_slot++;

    return result;
}

AST_Node *parse_Set(Parser *parser){
    Parser_Expect_Keyword(parser, KEYWORD_SET);
    if(parser->error_flag){
        return Make_AST_Node(AST_NONE);
    }
    AST_Node *result = Make_AST_Node(AST_SET);
    
    Token *name = Parser_Expect_Token(parser, TOKEN_IDENT);
    if(parser->error_flag){
        return result;
    }
    result->set.name = name->source;
    result->set.loc = name->loc;

    Symbol_Data *symbol = lookup_symbol(&parser->symbols, name->source);
    if(symbol == NULL){
        parser_Error(parser, name, "Variable has not been declared.\n");
        return result;
    }
    
    result->set.var_slot = symbol->variable_slot;

    Parser_Expect_Token(parser, TOKEN_ASSIGN);
    if(parser->error_flag){
        return result;
    }

    AST_Node *value = parse_Expr(parser, 0);
    result->set.value = value;
    if(!parser->error_flag 
        && (symbol->type == TYPE_STR) != (value->expr_type == TYPE_STR)){
        parser_Error(parser, name, "Does not match variable type.\n");
    }

    return result;

}

AST_Node* parse_Expr(Parser *parser, int min_prec){

    AST_Node *lhs = parse_Primary(parser);
    if(parser->error_flag){
        return lhs;
    }
    // Peek the next token
    Token *operator = Parser_Peek(parser,0);
    int precedence = get_Precedence(operator->token_kind);
    while (precedence > min_prec){
        //Consume
        parser->token_index++;
        AST_Node *rhs = parse_Expr(parser,precedence);
        if(parser->error_flag){
            Free_AST(rhs);
            return lhs;
        }
        if(lhs->expr_type == TYPE_STR || rhs->expr_type == TYPE_STR){
            parser_Error(parser, operator, "Unsupported operator for strings.\n");
            Free_AST(rhs);
            return lhs;
        }
        // Save the Binop Node
        AST_Node *node = Make_AST_Node(AST_BINOP);
        node->expr_type = precedence <= 3 ? TYPE_BOOL : TYPE_INT;
        node->binop.lhs = lhs;
        node->binop.rhs = rhs;
        node->binop.operator = operator->token_kind;
        lhs = node;
        operator = Parser_Peek(parser,0);
        precedence = get_Precedence(operator->token_kind);
    }
    return lhs;

}

AST_Node* parse_Return(Parser *parser){
    Parser_Expect_Keyword(parser, KEYWORD_RETURN);
    if(parser->error_flag){
        return Make_AST_Node(AST_NONE);
    }
    AST_Node *node = Make_AST_Node(AST_RETURN);
    AST_Node *return_expr = parse_Expr(parser,0);
    node->return_expr = return_expr;
    if(!parser->error_flag 
        && (parser->current_fn->fn.return_type == TYPE_STR) != (return_expr->expr_type == TYPE_STR)){
        parser_Error(parser, Parser_Peek(parser, -1), "String return type mismatch.\n");
    }
    return node;
}

AST_Node* parse_Statement(Parser *parser);
AST_List parse_Block(Parser *parser);

// Helper method that can parse either a single statement or a block
// which can be used both by if and while statement
AST_List parse_Stm_Or_Block(Parser *parser){
    // If the body starts with a brace, parse the whole block
    if(Parser_Peek(parser, 0)->token_kind == TOKEN_OPEN_BRACE){
        return parse_Block(parser);
    }
    // Parse single statement
    AST_List body = {0};
    AST_List_Append(&body, parse_Statement(parser));
    return body;
}

AST_Node* parse_If(Parser *parser){
    AST_Node *result = Make_AST_Node(AST_IF);

    Parser_Expect_Keyword(parser, KEYWORD_IF);
    if(parser->error_flag){
        return result;
    }

    // Parse the condition before reading the if body
    result->if_stmt.cond = parse_Expr(parser, 0);
        if(parser->error_flag){
        return result;
    }

    result->if_stmt.cond_Body = parse_Stm_Or_Block(parser);
    return result;
}

AST_Node* parse_While(Parser *parser){
    AST_Node *result = Make_AST_Node(AST_WHILE);
        Parser_Expect_Keyword(parser, KEYWORD_WHILE);
    if(parser->error_flag){
        return result;
    }

    // Save the condition so the loop can check it each time
    result->while_stmt.cond = parse_Expr(parser, 0);
        if(parser->error_flag){
        return result;
    }

    result->while_stmt.cond_Body = parse_Stm_Or_Block(parser);
    return result;

}

AST_Node* parse_Statement(Parser *parser){
    Token *token = Parser_Peek(parser,0);
    if(token->token_kind != TOKEN_KEYWORD){
        parser_Error(parser, token, "Expected a Keyword kind Token.\n");
        return Make_AST_Node(AST_NONE);
    }
    if(token->token_data.keyword == KEYWORD_RETURN){
        return parse_Return(parser);
    }else if(token->token_data.keyword == KEYWORD_LET){
        return parse_Let(parser);
    }else if(token->token_data.keyword == KEYWORD_SET){
        return parse_Set(parser);
    }else if(token->token_data.keyword == KEYWORD_CALL){
        Parser_Expect_Keyword(parser, KEYWORD_CALL);
        if(parser->error_flag){
            return Make_AST_Node(AST_NONE);
        }
        AST_Node *node = Make_AST_Node(AST_CALL_STMT);
        node->call_expr = parse_Call(parser, true);
        return node;
    }else if(token->token_data.keyword == KEYWORD_IF){
        return parse_If(parser);
    }else if(token->token_data.keyword == KEYWORD_WHILE){
        return parse_While(parser);
    }else{
        parser_Error(parser, token, "Unsupported Keyword Token.\n");
        return Make_AST_Node(AST_NONE);
    }
}

AST_List parse_Block(Parser *parser){
    AST_List list = {0};
    Parser_Expect_Token(parser, TOKEN_OPEN_BRACE);
    if(parser->error_flag){
        return list;
    }
    Token *token = Parser_Peek(parser,0);
    while(token->token_kind != TOKEN_CLOSE_BRACE 
            && token->token_kind != TOKEN_EOF){
        AST_List_Append(&list, parse_Statement(parser));
        if(parser->error_flag){
            return list;
        }
        token = Parser_Peek(parser,0);
        
    }
    Parser_Expect_Token(parser, TOKEN_CLOSE_BRACE);
    return list;
}

// Release the current function's symbol table while preserving its AST.
AST_Node *finish_parse_Fn(Parser *parser, AST_Node *node){
    free_symbol_table(&parser->symbols);
    // Finished this function, clear the recursive lookup
    parser->current_fn = NULL;
    return node;
}

typedef struct Builtin {
    const char *name;
    Type argument;
} Builtin;

const Builtin *lookup_builtin(String name){
    static const Builtin builtins[] = {
        {"print", TYPE_STR}, {"print_int", TYPE_INT}, {"print_nl", TYPE_NONE}
    };
    for(size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); i++){
        if(String_Equals_ConstChar(name, builtins[i].name)) return &builtins[i];
    }
    return NULL;
}

AST_Node* parse_Fn(Parser *parser){
    AST_Node *node = Make_AST_Node(AST_FN);
    Parser_Expect_Keyword(parser, KEYWORD_FN);
    if(parser->error_flag) return node;
    
    Token *token_name = Parser_Expect_Token(parser, TOKEN_IDENT);
    if(parser->error_flag) return node;
    node->fn.name = token_name->source;
    if(lookup_builtin(node->fn.name)){
        parser_Error(parser, token_name, "This name belongs to a built-in function.\n");
        return node;
    }

    Parser_Expect_Token(parser, TOKEN_OPEN_PAREN);
    if(parser->error_flag) return node;

    parser->symbols = make_symbol_table(16);
    parser->next_var_slot = 0;

    if(Parser_Peek(parser, 0)->token_kind != TOKEN_CLOSE_PAREN){
        while(true){
            Token *param_name = Parser_Expect_Token(parser, TOKEN_IDENT);
            if(parser->error_flag) return finish_parse_Fn(parser, node);
            Parser_Expect_Token(parser, TOKEN_COLON);
            if(parser->error_flag) return finish_parse_Fn(parser, node);
            Token *type = Parser_Expect_Token(parser, TOKEN_TYPE);
            if(parser->error_flag) return finish_parse_Fn(parser, node);

            Symbol_Data data = {
                .variable_slot = parser->next_var_slot,
                .type = type->token_data.type,
                .loc = param_name->loc,
            };
            if(!insert_symbol(&parser->symbols, param_name->source, data)){
                parser_Error(parser, param_name, "Parameter has already been declared.\n");
                return finish_parse_Fn(parser, node);
            }

            AST_Node *param = Make_AST_Node(AST_PARAM);
            param->param.name = param_name->source;
            param->param.type = type->token_data.type;
            param->param.loc = param_name->loc;
            param->param.var_slot = parser->next_var_slot;
            AST_List_Append(&node->fn.param, param);
            parser->next_var_slot++;

            if(Parser_Peek(parser, 0)->token_kind != TOKEN_COMMA) break;
            parser->token_index++;
        }
    }

    Parser_Expect_Token(parser, TOKEN_CLOSE_PAREN);
    if(parser->error_flag) return finish_parse_Fn(parser, node);

    Token *token_next = Parser_Peek(parser, 0);
    if(token_next->token_kind == TOKEN_ARROW){
        parser->token_index++;
        Token *token_rtntype = Parser_Expect_Token(parser, TOKEN_TYPE);
        if(parser->error_flag) return finish_parse_Fn(parser, node);
        node->fn.return_type = token_rtntype->token_data.type;
    }

    // Parameters are ready, allow the body to call this function
    parser->current_fn = node;
    node->fn.body = parse_Block(parser);
    node->fn.local_var_count = parser->next_var_slot;

    return finish_parse_Fn(parser, node);
}

AST_Node* parse_Call(Parser *parser, bool as_statement){
    AST_Node *node = Make_AST_Node(AST_CALL);
    // Expect the function name
    Token *fn_name = Parser_Expect_Token(parser, TOKEN_IDENT);
    if(parser->error_flag) return node;
    AST_Node *fn = lookup_function(parser, fn_name->source);
    const Builtin *builtin = lookup_builtin(fn_name->source);
    if(builtin && !as_statement){
        parser_Error(parser, fn_name, "Print functions must be called with the call keyword.\n");
        return node;
    }
    
    if(fn == NULL && builtin == NULL){
        parser_Error(parser, fn_name, "Function has not been declared.\n");
        return node;
    }
    node->call.name = fn_name->source;
    node->call.loc = fn_name->loc;

    if(builtin == NULL){
        node->call.return_type = fn->fn.return_type;
    }else{
        node->call.return_type = TYPE_NONE;
    }

    node->expr_type = node->call.return_type;

    Parser_Expect_Token(parser, TOKEN_OPEN_PAREN);
    if(parser->error_flag) return node;

    if(Parser_Peek(parser, 0)->token_kind != TOKEN_CLOSE_PAREN){
        while(true){
            AST_Node *arg = parse_Expr(parser, 0);
            AST_List_Append(&node->call.args, arg);
            if(parser->error_flag) return node;

            if(Parser_Peek(parser, 0)->token_kind != TOKEN_COMMA) break;
            parser->token_index++;
        }
    }

    Parser_Expect_Token(parser, TOKEN_CLOSE_PAREN);
    if(parser->error_flag) return node;


    long expected = 0;
    if(builtin == NULL){
        expected = fn->fn.param.count;
    }else if(builtin->argument != TYPE_NONE){
        expected = 1;
    }
    if(node->call.args.count != expected){
        parser_Error(parser, fn_name, "Incorrect number of arguments.\n");
    }
    if(parser->error_flag) return node;

    AST_Node *param = NULL;
    if(builtin == NULL){
        param = fn->fn.param.head;
    }
    for(AST_Node *arg = node->call.args.head; arg != NULL; arg = arg->next){
        Type type = builtin ? builtin->argument : param->param.type;
        if((type == TYPE_STR) != (arg->expr_type == TYPE_STR)){
            parser_Error(parser, fn_name, "Argument does not match the expected type.\n");
            return node;
        }
        if(param) param = param->next;
    }
    return node;
}


Parse_Result parse_Program(Token_Array tokens){
    Parser parser = {
        .token_arr = tokens,
        .token_index = 0,
        .error_flag = false,
        .symbols = {0},
        .next_var_slot = 0,
        .current_fn = NULL,
    };
    Parse_Result result = {
        .ast = Make_AST_Node(AST_PROGRAM),
        .success = false
    };
    parser.fns = &result.ast->program;
    Token *token = Parser_Peek(&parser,0);
    while(token->token_kind != TOKEN_EOF){
        AST_Node *node_fn = parse_Fn(&parser);
        // Preserve partial functions so Free_AST can clean them up.
        AST_List_Append(&result.ast->program, node_fn);
        if(parser.error_flag) break;
        token = Parser_Peek(&parser,0);
    }
    result.success = !parser.error_flag;
    return result;
}

void print_ast_with_indent(AST_Node *node, int depth){
    if (node == NULL){
        printf("%*s(null)\n", 2 * depth, "");
        return;
    }

    switch (node->kind){
        case AST_PROGRAM:
            printf("%*sprogram\n", 2 * depth, "");
            for (AST_Node *fn = node->program.head; fn != NULL; fn = fn->next){
                print_ast_with_indent(fn, depth + 1);
            }
            break;
        case AST_FN: {
            printf("%*sfn ", 2 * depth, "");
            if (node->fn.name.data != NULL){
                printf("%.*s", Print_String(node->fn.name));
            }else{
                printf("<missing name>");
            }
            switch (node->fn.return_type){
                case TYPE_NONE: printf("\n"); break;
                case TYPE_INT: printf(" -> int\n"); break;
                case TYPE_STR: printf(" -> str\n"); break;
                case TYPE_BOOL: printf(" -> bool\n"); break;
                default: printf(" -> <unknown type>\n"); break;
            }
            printf("%*sparameters%s\n", 2 * (depth + 1), "",
                   node->fn.param.head == NULL ? ": []" : ":");
            for (AST_Node *param = node->fn.param.head; param != NULL; param = param->next){
                print_ast_with_indent(param, depth + 2);
            }
            printf("%*sbody%s\n", 2 * (depth + 1), "",
                   node->fn.body.head == NULL ? ": []" : ":");
            for (AST_Node *stmt = node->fn.body.head; stmt != NULL; stmt = stmt->next){
                print_ast_with_indent(stmt, depth + 2);
            }
            break;
        }
        case AST_RETURN:
            printf("%*sreturn\n", 2 * depth, "");
            if (node->return_expr != NULL){
                print_ast_with_indent(node->return_expr, depth + 1);
            }
            break;
        case AST_STRING:
            printf("%*sstring \"%.*s\"\n", 2 * depth, "", Print_String(node->string_value));
            break;
        case AST_INTEGER:
            printf("%*sinteger %ld\n", 2 * depth, "", node->int_value);
            break;
        case AST_BINOP:
            printf("%*sbinary ", 2 * depth, "");
            Print_Token_Kind(node->binop.operator);
            printf("\n");
            print_ast_with_indent(node->binop.lhs, depth + 1);
            print_ast_with_indent(node->binop.rhs, depth + 1);
            break;
        case AST_LET:
            printf("%*slet %.*s: ", 2 * depth, "", Print_String(node->let.name));
            switch (node->let.type){
                case TYPE_INT: printf("int\n"); break;
                case TYPE_STR: printf("str\n"); break;
                case TYPE_BOOL: printf("bool\n"); break;
                case TYPE_NONE: printf("<missing type>\n"); break;
                default: printf("<unknown type>\n"); break;
            }
            if (node->let.initializer != NULL){
                printf("%*sinitializer:\n", 2 * (depth + 1), "");
                print_ast_with_indent(node->let.initializer, depth + 2);
            }else{
                printf("%*sinitializer: none\n", 2 * (depth + 1), "");
            }
            break;
        case AST_SET:
            printf("%*sset %.*s\n", 2 * depth, "", Print_String(node->set.name));
            printf("%*svalue:\n", 2 * (depth + 1), "");
            print_ast_with_indent(node->set.value, depth + 2);
            break;
        case AST_IDENT:
            printf("%*sidentifier %.*s\n", 2 * depth, "", Print_String(node->ident.name));
            break;
        case AST_PARAM:
            printf("%*sparameter %.*s: ", 2 * depth, "", Print_String(node->param.name));
            switch(node->param.type){
                case TYPE_INT: printf("int"); break;
                case TYPE_STR: printf("str"); break;
                case TYPE_BOOL: printf("bool"); break;
                case TYPE_NONE: printf("<missing type>"); break;
                default: printf("<unknown type>"); break;
            }
            printf(" (slot %d)\n", node->param.var_slot);
            break;
        case AST_CALL:
            printf("%*scall %.*s\n", 2 * depth, "", Print_String(node->call.name));
            printf("%*sarguments%s\n", 2 * (depth + 1), "",
                   node->call.args.head == NULL ? ": []" : ":");
            for(AST_Node *arg = node->call.args.head; arg != NULL; arg = arg->next){
                print_ast_with_indent(arg, depth + 2);
            }
            break;
        case AST_CALL_STMT:
            printf("%*scall statement (discard result)\n", 2 * depth, "");
            print_ast_with_indent(node->call_expr, depth + 1);
            break;
        case AST_IF:
            printf("%*sif\n", 2 * depth, "");
            printf("%*scondition:\n", 2 * (depth + 1), "");
            print_ast_with_indent(node->if_stmt.cond, depth + 2);
            printf("%*sbody%s\n", 2 * (depth + 1), "",
                   node->if_stmt.cond_Body.head == NULL ? ": []" : ":");
            for(AST_Node *stmt = node->if_stmt.cond_Body.head; stmt != NULL; stmt = stmt->next){
                print_ast_with_indent(stmt, depth + 2);
            }
            break;
        case AST_WHILE:
            printf("%*swhile\n", 2 * depth, "");
            printf("%*scondition:\n", 2 * (depth + 1), "");
            print_ast_with_indent(node->while_stmt.cond, depth + 2);
            printf("%*sbody%s\n", 2 * (depth + 1), "",
                   node->while_stmt.cond_Body.head == NULL ? ": []" : ":");
            for(AST_Node *stmt = node->while_stmt.cond_Body.head; stmt != NULL; stmt = stmt->next){
                print_ast_with_indent(stmt, depth + 2);
            }
            break;
        case AST_NONE:
            printf("%*sAST_NONE (invalid node)\n", 2 * depth, "");
            break;
        default:
            printf("%*sUnknown AST kind: %d\n", 2 * depth, "", node->kind);
            break;
    }
}

void print_ast(AST_Node *node)
{
	print_ast_with_indent(node, 0);
}
