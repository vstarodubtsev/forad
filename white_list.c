#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "main.h"

static struct list_ctx white_list;
static struct list_ctx *wlist = &white_list;

const char list_ram[] = "/tmp/whitelist.txt";
const char list_rom[] = "/etc/whitelist.txt";

void wl_init(void)
{
	memset (wlist, 0, sizeof (struct list_ctx));
	wl_loadf(list_ram);
}

struct list_item *wl_add_item(const char* id, time_t valid) //insert_tail
{
	struct list_item *item = wl_find_item(id);
	if (item) {
		item->valid = valid; //upd
		return item;
	}

	struct list_item *current =	(struct list_item* ) malloc( sizeof( struct list_item ) );
	if ( current == NULL ) {
		syslog(LOG_ERR, "wl add: unable to malloc");
		return NULL;
	}

	memset(current, 0, sizeof( struct list_item ));

	strncpy( current->id, id, ID_SIZE);
	current->id[ID_SIZE-1] = 0;

	current->valid = valid;

	current->prev = wlist->last;
	current->next = NULL;
	if ( wlist->last != NULL )
		wlist->last->next = current;
	if ( wlist->first == NULL )
		wlist->first = current;

	wlist->items_count++;

	wlist->last = current;

	wl_dump_ram();

	return current;
}

struct list_item *wl_insert_head(const char* id, time_t valid)
{
	struct list_item *item = wl_find_item(id);
	if (item)
		return item;

	/* Выделение памяти под новый элемент списка */
	struct list_item *current =	(struct list_item* ) malloc( sizeof( struct list_item ) );
	if ( current == NULL ) {
		syslog(LOG_ERR, "wl insert: unable to malloc");
		exit(1);
	}

	memset(current, 0, sizeof( struct list_item ));

	strncpy( current->id, id, ID_SIZE);
	current->id[ID_SIZE-1] = 0;

	current->valid = valid;

	current->prev = NULL;
	current->next = wlist->first;

	if ( wlist->last == NULL )
		wlist->last = current;

	if (wlist->first != NULL)
		wlist->first->prev = current;

	wlist->first = current;

	wlist->items_count++;

	wl_dump_ram();

	return current;
}

void wl_del_item_id(const char* id)
{
	wl_del_item(wl_find_item(id));
}

void wl_del_item(struct list_item *current)
{
	if (!current)
		return;

	if ( wlist->first == current )
		wlist->first = current->next;

	if ( wlist->last == current )
		wlist->last = current->prev;

	if ( current->next != NULL )
		current->next->prev = current->prev;

	if ( current->prev != NULL )
		current->prev->next = current->next;

	if (wlist->items_count)
		wlist->items_count--;
	else
		syslog (LOG_ERR, "items_count err");

	free( current );

	wl_dump_ram();
}

struct list_item * wl_find_item(const char* id)
{
	struct list_item* current = wlist->first;
	while( current != NULL ) {
		if ( !strcasecmp(current->id, id) )
			return current;
		current = current->next;
	}

	return NULL;
}

void wl_print(void)
{
	struct list_item* current = wlist->first;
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

void wl_destroy(void)
{
	struct list_item *current = wlist->first, *next_current = NULL;
	while (current != NULL) {
		next_current = current->next;
		free( current );
		current = next_current;
	}

	wlist->first = NULL;
	wlist->last = NULL;
	wlist->items_count = 0;
}


void wl_dump_rom(void)
{
	wl_dumpf(list_rom);
}


void wl_dump_ram(void)
{
	wl_dumpf(list_ram);
}


void wl_dumpf(const char* filename)
{
	if (!filename)
		return;

	FILE *fd = fopen(filename, "w");

	if (!fd) {
		syslog (LOG_ERR, "Unable to dump list to file %s", filename);
		return;
	}

	struct list_item* current = wlist->first;
	if ( current == NULL ) {
		fclose(fd);
		return;
	}

	while( current != NULL ) {
		fprintf(fd, "%s = %ld\n", current->id, current->valid );
		current = current->next;
	}

	fclose(fd);
}


void wl_loadf(const char* filename)
{
	if (!filename)
		return;

	FILE *fd = fopen(filename, "r");

	if (!fd) {
		syslog (LOG_ERR, "Unable to load list from file %s", filename);
		return;
	}

	char id[ID_SIZE];
	time_t valid;
	int ret;

	while(fscanf(fd, "%8s = %ld\n", id, &valid) == 2 ||
	      fscanf(fd, "%14s = %ld\n", id, &valid) == 2) {
		if (str_to_rfid_id(id))
			wl_add_item(id, valid);
	}

	fclose(fd);
}


int check_tag(const char* id)
{
	struct list_item *tag = wl_find_item(id);
	if (!tag)
		return -1; //not found

	if (tag->valid == VALID_INFINITY) {
		return 0;

	} else if (tag->valid > time(NULL)) {
		return 0;

	} else {
		wl_del_item(tag);
		return -2; //expired
	}
}


int update_white_list(const char *idtag, enum cs__AuthorizationStatus status, time_t *expiryDate)
{
	int is_valid = 0;

	time_t expiry = expiryDate? *expiryDate: VALID_INFINITY;

	if ((status == cs__AuthorizationStatus__Accepted ||
		 status == cs__AuthorizationStatus__ConcurrentTx) &&
		 ((expiry > time(NULL)) || (expiry == VALID_INFINITY)))
	{
		is_valid = 1;
		wl_add_item(idtag, expiry);
	} else {
		wl_del_item_id(idtag);
	}

	return is_valid;
}
