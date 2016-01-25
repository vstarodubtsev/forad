#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "main.h"


void init_list(struct list_ctx *list)
{
	memset (list, 0, sizeof (struct list_ctx));
}

struct list_item *add_item(struct list_ctx *list, const char* id, time_t valid) //insert_tail
{
	struct list_item *item = find_item(list, id);
	if (item) {
		item->valid = valid; //upd
		return item;
	}

	struct list_item *current =	(struct list_item* ) malloc( sizeof( struct list_item ) );
	if ( current == NULL ) {
		syslog(LOG_ERR, "wl add: unable to malloc");
		return NULL;
	}

	strncpy( current->id, id, ID_SIZE);
	current->id[ID_SIZE-1] = 0;

	current->valid = valid;
	

	current->prev = list->last;
	current->next = NULL;
	if ( list->last != NULL )
		list->last->next = current;
	if ( list->first == NULL )
		list->first = current;

	list->items_count++;

	list->last = current;
	return current;
}

struct list_item *insert_head(struct list_ctx *list, const char* id, time_t valid)
{
	struct list_item *item = find_item(list, id);
	if (item)
		return item;

	/* Выделение памяти под новый элемент списка */
	struct list_item *current =	(struct list_item* ) malloc( sizeof( struct list_item ) );
	if ( current == NULL ) {
		syslog(LOG_ERR, "wl insert: unable to malloc");
		exit(1);
	}

	strncpy( current->id, id, ID_SIZE);
	current->id[ID_SIZE-1] = 0;

	current->valid = valid;



	current->prev = NULL;
	current->next = list->first;

	if ( list->last == NULL )
		list->last = current;

	if (list->first != NULL)
		list->first->prev = current;

	list->first = current;

	list->items_count++;

	return current;
}


void del_item(struct list_ctx *list, struct list_item *current)
{
	if (!current)
		return;

	/* Обновление связей */
	if ( list->first == current )
		list->first = current->next;

	if ( list->last == current )
		list->last = current->prev;

	if ( current->next != NULL )
		current->next->prev = current->prev;

	if ( current->prev != NULL )
		current->prev->next = current->next;

	if (list->items_count)
		list->items_count--;
	else
		syslog (LOG_ERR, "items_count err");

	free( current );
}

struct list_item * find_item(struct list_ctx *list, const char * id)
{
	struct list_item* current = list->first;
	while( current != NULL ) {
		if ( !strcmp(current->id, id) )
			return current;
		current = current->next;
	}

	return NULL;
}

void print_list(struct list_ctx *list)
{
	struct list_item* current = list->first;
	if ( current == NULL ) {
		syslog(LOG_DEBUG, "wl empty");
		return;
	}

	while( current != NULL ) {
		syslog(LOG_DEBUG, "key=%s, valid=%ld\n",
		current->id, current->valid );
		current = current->next;
	}
	return;
}

void destroy_list(struct list_ctx *list)
{
	struct list_item *current = list->first, *next_current = NULL;
	while (current != NULL) {
		next_current = current->next;
		free( current );
		current = next_current;
	}

	list->first = NULL;
	list->last = NULL;
	list->items_count = 0;
}

void list_dumpf(struct list_ctx *list, const char* filename)
{
	if (!list || !filename)
		return;

	FILE *fd = fopen(filename, "w");

	if (!fd) {
		syslog (LOG_ERR, "Unable to dump list to file %s", filename);
		return;
	}

	struct list_item* current = list->first;
	if ( current == NULL ) {
		fclose(fd);
		return;
	}

	while( current != NULL ) {
		fprintf(fd, "%s = %ld\n",	current->id, current->valid );
		current = current->next;
	}

	fclose(fd);
}

void list_loadf(struct list_ctx *list, const char* filename)
{
	if (!list || !filename)
		return;

	FILE *fd = fopen(filename, "r");

	if (!fd) {
		syslog (LOG_ERR, "Unable to load list from file %s", filename);
		return;
	}

	char id[ID_SIZE];
	time_t valid;
	int ret;

	while(fscanf(fd, "%8s = %ld\n", id, &valid) == 2) {
		add_item(list, id, valid);
	}

	fclose(fd);
}
