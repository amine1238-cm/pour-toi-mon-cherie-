//Blatt2:
//Name : Amine Lajmi 
//Partner: Taha Mahjoub
#include "halde.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>

/// Magic value for occupied memory chunks.
#define MAGIC ((void*)0xbaadf00d)

/// Size of the heap (in bytes).
#define SIZE (1024*1024*1)

/// Memory-chunk structure.
struct mblock {
	struct mblock *next;
	size_t size;
	char memory[];
};

/// Canary wrapper around the memory, used to detect writes beyond mem.
/// That is, if we write beyond the boundaries of mem, then we overwrite
/// the canary (enabling the tests to detect this edge case).
struct canary {
	char mem[SIZE];
	int can;
};
struct canary canary = {.mem={0},.can = 0xdeadb33f};

/// Heap-memory area. Due to the conversion sizeof(memory) does not work, sizeof(canary.mem) works.
char *memory = (char *) canary.mem;

/// Pointer to the first element of the free-memory list.
static struct mblock *head;
static int initialized = 0;

/// Helper function to visualise the current state of the free-memory list.
void halde_print(void) {
	struct mblock* lauf = head;

	// Empty list
	if ( head == NULL ) {
		fprintf(stderr, "(empty)\n");
		return;
	}

	// Print each element in the list
	fprintf(stderr, "HEAD:  ");
	while ( lauf ) {
		fprintf(stderr, "(addr: 0x%08zx, off: %7zu, ", (uintptr_t) lauf, (uintptr_t)lauf - (uintptr_t)memory);
		fflush(stderr);
		fprintf(stderr, "size: %7zu)", lauf->size);
		fflush(stderr);

		if ( lauf->next != NULL ) {
			fprintf(stderr, "\n  -->  ");
			fflush(stderr);
		}
		lauf = lauf->next;
	}
	fprintf(stderr, "\n");
	fflush(stderr);
}

void *halde_malloc (size_t size) {
	//MALLOC_NOT_IMPLEMENTED_MARKER: remove this line to activate malloc related test cases
	// TODO: implement me!
	// the case where the size is nothing 
	if (size == 0){
		return NULL;
	}
	// initialze the heap 
	if (!initialized){
		head = (struct mblock*) memory;
		head->next = NULL;
		head->size = SIZE - sizeof(struct mblock);
		initialized = 1;
	}

	struct mblock *prev = NULL;
	struct mblock *curr = head;
	
	//durchlaufe the list and finding  the first element that fits with the corresponding size 
	while (curr && curr ->size < size){
		prev = curr;
		curr = curr->next;
	}

	//if we did not find an element that suit the corresponding size 
	if(!curr){
		errno = ENOMEM;
		return NULL;
	}
	//if there is an element that fit with at least 1 byte of memory  then we split  
	if (curr->size >= size + sizeof(struct mblock) +1){
		struct mblock *new_free =(struct mblock*) (curr->memory + size);

		new_free->size = curr->size - size - sizeof(struct mblock);
		new_free->next =  curr->next;

		if (prev) prev->next = new_free;
		else head = new_free;

		curr->size = size;
	}
	else{
		if (prev) prev->next = curr->next;
		else head =  curr->next;
	}

	curr->next = (struct mblock*) MAGIC;


	return (void*) curr->memory;
}

void halde_free (void *ptr) {
	//FREE_NOT_IMPLEMENTED_MARKER: remove this line to activate free related test cases

	//MERGE_NOT_IMPLEMENTED_MARKER: remove this line to activate merge related test cases

	// TODO: implement me!

	//if the pointer is Null then we does  nothing
	if (ptr == NULL){
		return;
	}

	struct mblock *block = (struct mblock*) ((char*)ptr - sizeof(struct mblock));


	if(block->next != (struct mblock*) MAGIC){
		abort();
	}

	if (head == NULL || block < head ){
		block->next = head;
		head = block;
	}
	else{
		struct mblock *curr = head;
		while (curr->next && curr->next < block) {
			curr = curr->next;
		}
		block->next = curr->next;
		curr->next = block;
	}

	struct mblock *curr = head;
	while (curr && curr->next){
		struct mblock *next = curr->next;


		char *end_curr = (char*)curr + sizeof(struct mblock) + curr->size;

		if((struct mblock*) end_curr == next ){
			curr->size += sizeof(struct mblock) + next->size;
			curr->next = next->next;

		}
		else {
			curr = curr->next;
		}
	}
	return;
}
