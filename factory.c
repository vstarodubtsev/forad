#include "main.h"

#define VENDOR    "RSIE"   //Ryazan State Instrument-making Enterprise
#define MODEL     "Fora"
#define SN        "101"    //Must be read from ROM
#define BOX_SN    "0"      //Must be read from ROM
#define FW_VER    "1.00"   //Use git version?
#define CP_PORT    8080


const char *factory_get_chargeboxident(void)
{
	return MODEL SN "_" BOX_SN;
}


const char *factory_get_vendor(void)
{
	return VENDOR;
}


const char *factory_get_model(void)
{
	return MODEL;
}


const char *factory_get_serial(void)
{
	return SN;
}


const char *factory_get_box_serial(void)
{
	return BOX_SN;
}


const char *factory_get_server_url(void)
{
	return "109.94.177.60:8888";
	//return "127.0.0.1:8081";
}


const char *get_fw_version(void)
{
	return FW_VER;
}


const char *get_souce_url(void)
{
	//TODO pptp + iproute2
	return "127.0.0.1:8080";
}

int get_souce_port(void)
{
	return CP_PORT;
}


int factory_init(void)
{
	//TODO read data from uboot via fw_printenv

	return 0;
}
