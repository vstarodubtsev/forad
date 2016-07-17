#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "options.h"
#include "main.h"
#include "utils.h"

#define N_ELEMENTS(X)           (sizeof(X)/sizeof(*(X)))

struct option * ary_options = NULL;
int num_options = 0;

static const struct {
	enum foraconfigoptions id;
	const char *name;
} optionids[] = {
	{ OPT_CS_SERVER_URL, "server_url" },
	{ OPT_CP_SOURCE_URL, "cp_source_url" },
	{ OPT_CP_PORT,       "cp_port" },

	{ OPT_VENDOR_NAME,   "vendor" },
	{ OPT_MODEL_NAME,    "model" },

	{ OPT_SERIAL,        "serial_number" },
	{ OPT_BOX_SERIAL,    "box_serial_number" },
	{ OPT_METER_SERIAL,  "meter_serial_number" },

	{ OPT_CONNECTOR_IDS, "connectors_ids" },

	{ OPT_RCCB_TEST,     "test_rccb" },
	{ OPT_RFID,          "known_rfid" },
	{ OPT_AUTONOMOUS,    "autonomous" },
	{ OPT_DOOR_ACTUATOR, "actuator_on_time_ms" }
};

const char *get_option_name(enum foraconfigoptions id)
{
	if (id <= OPT_INVALID)
		return "";

	if (id >= OPT_MAX)
		return "";

	return optionids[id-1].name;
}

const char* get_option_val(enum foraconfigoptions id)
{
	int i;
	for (i=0; i<num_options; i++) {

		if (ary_options[i].id == id)
			return ary_options[i].value;

	}

	//syslog(LOG_ERR, "option %s not found", get_option_name(id));

	return NULL;
}

int readoptionsfile(const char* fname)
{
	FILE *hfile = NULL;
	char buffer[1024];
	char *equals;
	char *name;
	char *value;
	char *t;
	int linenum = 0;
	int i;
	enum foraconfigoptions id;

	if(!fname || *fname == '\0')
		return -1;

	memset(buffer, 0, sizeof(buffer));

	if(!(hfile = fopen(fname, "r"))) {
		syslog(LOG_DEBUG, "Unable to read conf from file %s\n", fname);
		return -1;
	}

	syslog(LOG_DEBUG, "Reading configuration from file %s\n", fname);

	while(fgets(buffer, sizeof(buffer), hfile))	{

		linenum++;
		t = strchr(buffer, '\n');
		if (t) {
			*t = '\0';
			t--;
			while((t >= buffer) && isspace(*t))
			{
				*t = '\0';
				t--;
			}
		}

		/* skip leading whitespaces */
		name = buffer;
		while (isspace(*name))
			name++;

		/* check for comments or empty lines */
		if (name[0] == '#' || name[0] == '\0') continue;

		if (!(equals = strchr(name, '=')))
		{
			syslog(LOG_ERR, "parsing error. file %s line %d : %s",
			        fname, linenum, name);
			continue;
		}

		/* remove ending whitespaces */
		for (t = equals - 1;  t> name && isspace(*t); t--)
			*t = '\0';

		*equals = '\0';
		value = equals+1;

		/* skip leading whitespaces */
		while (isspace(*value))
			value++;

		id = OPT_INVALID;
		for (i = 0; i < (int)N_ELEMENTS(optionids); i++)
		{
			//printf("%2d %2d %s %s\n", i, optionids[i].id, name, optionids[i].name);

			if (0 == strcmp(name, optionids[i].name))
			{
				id = optionids[i].id;
				break;
			}
		}

		if (id == OPT_INVALID) {
			if (strcmp(name, "include") == 0)
				readoptionsfile(value);
			else
				syslog(LOG_ERR, "parsing error file %s line %d : %s=%s",
				        fname, linenum, name, value);

		} else if (id == OPT_RCCB_TEST) {
			set_rccb_config( !strcmp(value, "yes") );

		} else if (id == OPT_AUTONOMOUS) {
			set_automomous( !strcmp(value, "yes") );

		} else if (id == OPT_RFID) {

			if (str_to_rfid_id(value) &&
				wl_add_item(value, VALID_INFINITY))
			{
				syslog(LOG_INFO, "added static rfid [%s]", value);
			} else {
				syslog(LOG_ERR, "rfid parsing error file %s line %d : %s=%s",
				        fname, linenum, name, value);
			}

		} else if (id == OPT_DOOR_ACTUATOR) {

			if (set_actuator_periods(value))
				syslog(LOG_ERR, "act parsing error file %s line %d : %s=%s",
				        fname, linenum, name, value);

		} else {
			num_options++;
			t = realloc(ary_options, num_options * sizeof(struct option));
			if(!t) {
				syslog(LOG_ERR, "memory allocation error: %s=%s\n",
					name, value);
				num_options--;
				continue;
			} else {
				ary_options = (struct option *)t;
			}

			ary_options[num_options-1].id = id;
			strncpyt(ary_options[num_options-1].value, value, MAX_OPTION_VALUE_LEN);
		}

	}

	fclose(hfile);

	return 0;
}

void print_options(void)
{
	int i;

	for (i=0; i<num_options; i++) {

		syslog(LOG_DEBUG, "%2d: %s=%s\n", i, get_option_name(ary_options[i].id), ary_options[i].value);
	}
}

void freeoptions(void)
{
	if(ary_options)	{
		free(ary_options);
		ary_options = NULL;
		num_options = 0;
	}
}

