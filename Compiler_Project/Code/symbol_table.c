// Hash table for our symbols

typedef struct Symbol_Data
{
	int variable_slot; // For local variables, keep track of which slot it maps to
	Type type;
	Loc loc; // Where the symbol was declared
} Symbol_Data;

typedef struct Symbol
{
	String name; // Key we look up the entry by
	Symbol_Data data;
	struct Symbol *next; // For external chaining
} Symbol;

typedef struct Symbol_Table
{
	Symbol **symbols; // This points to the first entry of the symbol table linked list
	long number_of_slots; // Number of hashed buckets
	long entry_count; // Numbler of symbols
} Symbol_Table;


// This method initialize a Symbol Table 
Symbol_Table make_symbol_table(long number_of_slots)
{
	if (number_of_slots <= 0) {
		number_of_slots = 16;
	}

	Symbol_Table result = {
		.symbols = calloc(number_of_slots, sizeof(((Symbol_Table*)0)->symbols[0])),
		.number_of_slots = number_of_slots,
		.entry_count = 0,
	};
	if (result.symbols == NULL) {
		fprintf(stderr, "Error: Could not allocate symbol table.\n");
		exit(1);
	}
	return result;
}

// Names are counted strings: do not read past name.length looking for a NUL.
unsigned long hash_symbol_name(String name)
{
	unsigned long hash = 5381;
	for (long i = 0; i < name.length; i++) {
		hash = hash * 33 + (unsigned char)name.data[i];
	}
	return hash;
}

Symbol_Data *lookup_symbol(Symbol_Table *table, String name);
void grow_table(Symbol_Table *table, long new_number_of_slots);

// insert_symbol(table, node->name, (Symbol_Data){.variable_slot = get_next_variable_slot()});

bool insert_symbol(Symbol_Table *table, String name, Symbol_Data data)
{
	if (lookup_symbol(table, name) != NULL) return false;

	// Grow before inserting when the buckets are at least 75% full on average.
	if (table->entry_count >= table->number_of_slots - table->number_of_slots / 4) {
		grow_table(table, table->number_of_slots * 2);
	}
	unsigned long bucket = hash_symbol_name(name) % table->number_of_slots;
	Symbol *symbol = malloc(sizeof(*symbol));
	if (symbol == NULL) {
		fprintf(stderr, "Error: Could not allocate symbol.\n");
		exit(1);
	}
	// Borrow the name from the source buffer, which must outlive the table.
	*symbol = (Symbol){.name = name, .data = data, .next = table->symbols[bucket]};
	table->symbols[bucket] = symbol;
	table->entry_count++;
	return true;
}

Symbol_Data *lookup_symbol(Symbol_Table *table, String name)
{
	unsigned long bucket = hash_symbol_name(name) % table->number_of_slots;
	for (Symbol *symbol = table->symbols[bucket]; symbol != NULL; symbol = symbol->next) {
		if (String_Equals(symbol->name, name)) return &symbol->data;
	}
	return NULL;
}

void grow_table(Symbol_Table *table, long new_number_of_slots)
{
	if (new_number_of_slots <= table->number_of_slots) return;
	Symbol **new_symbols = calloc(new_number_of_slots, sizeof(*new_symbols));
	if (new_symbols == NULL) {
		fprintf(stderr, "Error: Could not grow symbol table.\n");
		exit(1);
	}
	for (long i = 0; i < table->number_of_slots; i++) {
		Symbol *symbol = table->symbols[i];
		while (symbol != NULL) {
			Symbol *next = symbol->next;
			unsigned long bucket = hash_symbol_name(symbol->name) % new_number_of_slots;
			symbol->next = new_symbols[bucket];
			new_symbols[bucket] = symbol;
			symbol = next;
		}
	}
	// Relink existing nodes so pointers returned by lookup remain valid.
	free(table->symbols);
	table->symbols = new_symbols;
	table->number_of_slots = new_number_of_slots;
}

void free_symbol_table(Symbol_Table *table)
{
	for (long i = 0; i < table->number_of_slots; i++) {
		Symbol *symbol = table->symbols[i];
		while (symbol != NULL) {
			Symbol *next = symbol->next;
			free(symbol);
			symbol = next;
		}
	}
	free(table->symbols);
	*table = (Symbol_Table){0};
}
