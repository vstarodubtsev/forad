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

extern void init_list(struct list_ctx *list);

extern struct list_item *add_item(struct list_ctx *list, const char* id, time_t valid);
extern struct list_item *insert_head(struct list_ctx *list, const char* id, time_t valid);
extern void              del_item(struct list_ctx *list, struct list_item *current);
extern struct list_item *find_item(struct list_ctx *list, const char * id);
extern void              print_list(struct list_ctx *list);
extern void              destroy_list(struct list_ctx *list);

#endif //WHITE_LIST_H_
