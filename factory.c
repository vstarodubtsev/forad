#include "main.h"

#define VENDOR    "RSIE"   //Ryazan State Instrument-making Enterprise
#define MODEL     "Fora"
#define SN        "101"    //Must be read from ROM
#define BOX_SN    "0"      //Must be read from ROM
#define FW_VER    "1.0.6.1"
#define CP_PORT    8080

static  int cp_port = CP_PORT;

const char *factory_get_chargeboxident(void)
{
	return MODEL SN "_" BOX_SN;
}


const char *factory_get_vendor(void)
{
	const char *vendor = get_option_val(OPT_VENDOR_NAME);

	if (vendor)
		return vendor;

	return VENDOR;
}


const char *factory_get_model(void)
{
	const char *model = get_option_val(OPT_MODEL_NAME);

	if (model)
		return model;

	return MODEL;
}


const char *factory_get_serial(void)
{
	const char *sn = get_option_val(OPT_SERIAL);

	if (sn)
		return sn;

	return SN;
}

const char *factory_get_box_serial(void)
{
	const char *sn = get_option_val(OPT_BOX_SERIAL);

	if (sn)
		return sn;

	return BOX_SN;
}

const char *factory_get_meter_serial(void)
{
	const char *sn = get_option_val(OPT_METER_SERIAL);

	if (sn)
		return sn;

	return "N/A";
}

const char *factory_get_server_url(void)
{
	const char *url = get_option_val(OPT_CS_SERVER_URL);

	if (url)
		return url;

	return "http://85.249.119.180:8081";
}


const char *get_fw_version(void)
{
	return FW_VER;
}


const char *get_souce_url(void)
{
	const char *url = get_option_val(OPT_CP_SOURCE_URL);

	if (url)
		return url;

	const char* source_ip = get_ip4(get_gateway_iface());

	if (source_ip) {
		int port = get_source_port();
		static char buf[INET_ADDRSTRLEN + 15];

		snprintf(buf, sizeof buf, "http://%s:%d", source_ip, port);

		return buf;
	}

	return "http://cp_station_unset.grpz.ru:8081";
}

static void read_source_port(void)
{
	const char *port = get_option_val(OPT_CP_SOURCE_URL);

	if (port) {
		int pn = strtol(port, NULL, 10);

		if (pn > 0 && pn < 65536 )
			cp_port = pn;
	}
}

int get_source_port(void)
{
	return cp_port;
}


int factory_init(void)
{
	//TODO read data from uboot via fw_printenv
	read_source_port();

	return 0;
}
