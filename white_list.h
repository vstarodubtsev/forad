#ifndef WHITE_LIST_H_
#define WHITE_LIST_H_

#include "soapH.h"

#define ID_SIZE 15
#define VALID_INFINITY	0

struct list_item {
	char id[ID_SIZE];
	time_t valid;
	struct list_item *next, *prev;
};

struct list_ctx {
	struct list_item *first;
	struct list_item *last;
	int items_count;
};

extern void wl_init(void);

extern struct list_item *wl_add_item(const char* id, time_t valid);
extern struct list_item *wl_insert_head(const char* id, time_t valid);
extern void              wl_del_item_id(const char* id);
extern void              wl_del_item(struct list_item *current);
extern struct list_item *wl_find_item(const char * id);
extern void              wl_print(void);
extern void              wl_destroy(void);

extern void wl_loadf(const char* filename);
extern void wl_dumpf(const char* filename);

extern void wl_dump_ram(void);
extern void wl_dump_rom(void);

extern int  check_tag(const char* id);

extern int update_white_list(const char *idtag, enum cs__AuthorizationStatus status, time_t *expiryDate);

#endif //WHITE_LIST_H_
