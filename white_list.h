#ifndef WHITE_LIST_H_
#define WHITE_LIST_H_

#define ID_SIZE 9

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

extern void init_list(void);

extern struct list_item *add_item(const char* id, time_t valid);
extern struct list_item *insert_head(const char* id, time_t valid);
extern void              del_item(struct list_item *current);
extern struct list_item *find_item(const char * id);
extern void              print_list(void);
extern void              destroy_list(void);
extern void              list_loadf(const char* filename);
extern void              list_dumpf(const char* filename);

#endif //WHITE_LIST_H_
