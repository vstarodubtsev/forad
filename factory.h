#ifndef FACTORY_H_
#define FACTORY_H_

extern const char *factory_get_chargeboxident(void);
extern const char *factory_get_vendor(void);
extern const char *factory_get_model(void);
extern const char *factory_get_serial(void);
extern const char *factory_get_box_serial(void);
extern const char *factory_get_meter_serial(void);
extern const char *factory_get_server_url(void);
extern const char *get_fw_version(void);
extern const char *get_souce_url(void);
extern int get_source_port(void);

extern int factory_init(void);

#endif //FACTORY_H_
