#ifndef OPTIONS_H__
#define OPTIONS_H__

enum foraconfigoptions {
	OPT_INVALID = 0,

	OPT_CS_SERVER_URL = 1, /* Central System URL */
	OPT_CP_SOURCE_URL,     /* Charge Point server source URL */
	OPT_CP_PORT,           /* Charge Point server port */

	OPT_VENDOR_NAME,
	OPT_MODEL_NAME,

	OPT_SERIAL,            /* Serial number */
	OPT_BOX_SERIAL,        /* Charge box serial number */
	OPT_METER_SERIAL,

	OPT_CONNECTOR_IDS,     /* Comma separated connector idents */

	OPT_RCCB_TEST,         /* Enable testing routine for automatic RCCB */
	OPT_RFID,              /* Add static rfid */
	OPT_AUTONOMOUS,        /* Disable OCPP activity */
	OPT_DOOR_ACTUATOR,     /* Door actuator on time in ms */

	OPT_MAX
};

extern const char *get_option_name(enum foraconfigoptions id);
extern const char* get_option_val (enum foraconfigoptions id);

extern int  readoptionsfile(const char* fname);
extern void print_options(void);
extern void freeoptions(void);

#define MAX_OPTION_VALUE_LEN (200)

struct option
{
	enum foraconfigoptions id;
	char value[MAX_OPTION_VALUE_LEN];
};

extern struct option * ary_options;
extern int num_options;

#endif //OPTIONS_H__

