#include "main.h"

                                        //PRB  LEN  CMD
const unsigned char select_card[]       ={0xBA,0x02,0x01,0xB9};
const unsigned char login_sector0[]     ={0xBA,0x0A,0x02,0x00,0xAA,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00};
const unsigned char login_sector1[]     ={0xBA,0x0A,0x02,0x01,0xAA,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00};
const unsigned char read_block1[]       ={0xBA,0x03,0x03,0x01,0x00};
const unsigned char write_block1[]      ={0xBA,0x13,0x04,0x01,0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,0x00};
const unsigned char read_value[]        ={0xBA,0x03,0x05,0x05,0x00};
const unsigned char initialize_value[]  ={0xBA,0x07,0x06,0x04,0x00,0x00,0x00,0x01,0x00};
const unsigned char increment_value[]   ={0xBA,0x07,0x08,0x04,0x00,0x00,0x00,0x20,0x00};
const unsigned char decrement_value[]   ={0xBA,0x07,0x09,0x04,0x03,0x00,0x00,0x00,0x00};
const unsigned char copy_value[]        ={0xBA,0x04,0x0A,0x04,0x05,0x00};
const unsigned char read_ul_page5[]     ={0xBA,0x03,0x10,0x05,0x00};
const unsigned char write_ul_page5[]    ={0xBA,0x07,0x11,0x05,0x11,0x22,0x33,0x44,0x00};
const unsigned char turn_on_led[]       ={0xBA,0x03,0x40,0x01,0x00};
const unsigned char turn_off_led[]      ={0xBA,0x03,0x40,0x00,0x00};

#define SL025_FROM_HOST_PREAMBLE     0xBA
#define SL025_TO_HOST_PREAMBLE       0xBD

//SL025 commands
#define SL025_CMD_SEL_CARD   0x01 //Select Mifare card
#define SL025_CMD_LOGIN_SECT 0x02 //Login to a sector
#define SL025_CMD_RD_DBLOCK  0x03 //Read a data block
#define SL025_CMD_WR_BLOCK   0x04 //Write a data block
#define SL025_CMD_RD_BLOCK   0x05 //Read a value block
#define SL025_CMD_INIT_BLOCK 0x06 //Initialize a value block
#define SL025_CMD_WR_KEY_A   0x07 //Write master key (key A)
#define SL025_CMD_INC_VAL    0x08 //Increment value
#define SL025_CMD_DEC_VAL    0x09 //Decrement value
#define SL025_CMD_CP_VAL     0x0A //Copy value
#define SL025_CMD_RD_PAGE    0x10 //Read a data page (UltraLight & NTAG203)
#define SL025_CMD_WR_PAGE    0x11 //Write a data page (UltraLight& NTAG203)
#define SL025_CMD_DOWNLD_KEY 0x12 //Download Key
#define SL025_CMD_LOGIN_KEY  0x13 //Login sector via stored Key
#define SL025_CMD_MANAGE_LED 0x40 //Manage Red Led
#define SL025_CMD_GET_FW_VER 0xF0 //Get firmware version

//SL025 status
#define SL025_ST_SUCCEED     0x00 //Operation succeed
#define SL025_ST_NO_TAG      0x01 //No tag
#define SL025_ST_LOGIN_OK    0x02 //Login succeed
#define SL025_ST_LOGIN_FAIL  0x03 //Login fail
#define SL025_ST_RD_FAIL     0x04 //Read fail
#define SL025_ST_WR_FAIL     0x05 //Write fail
#define SL025_ST_RD_WR_FAIL  0x06 //Unable to read after write
#define SL025_ST_ADDR_OVFL   0x08 //Address overflow
#define SL025_ST_KEY_FAIL    0x09 //Download Key fail
#define SL025_ST_NAUTH       0x0D //Not authenticate
#define SL025_ST_NVAL_BLOCK  0x0E //Not a value block
#define SL025_ST_CSUM_ERR    0xF0 //Checksum error
#define SL025_ST_CMDC_ERR    0xF1 //Command code error

//Mifare types
#define MIRAFE_1K_4U  0x01 //Mifare 1k, 4 byte UID
#define MIRAFE_1K_7U  0x02 //Mifare 1k, 7 byte UID
#define MIRAFE_UL_7U  0x03 //Mifare UltraLight or NATG203[2], 7 byte UID
#define MIRAFE_4K_4U  0x04 //Mifare 4k, 4 byte UID
#define MIRAFE_4K_7U  0x05 //Mifare 4k, 7 byte UID
#define MIRAFE_DF_7U  0x06 //Mifare DesFire, 7 byte UID
#define MIRAFE_OTHER  0x0A //Other

//SL025_CMD_SEL_CARD return example
//     len  cmd  st   crc
//0xbd 0x03 0x01 0x01 0xbe
//	   len	cmd	 st   id1  id2  id3  id3  type crc
//0xbd 0x08 0x01 0x00 0x69 0x7d 0x2e 0x3b 0x01 0xb4
//0xbd 0x08 0x01 0x00 0x74 0x48 0x5e 0x45 0x01 0x92



#define RFID_RX_BUFF_SIZE    60
#define RFID_POLL_DELAY_MS	 2000
#define RFID_WAIT_DELAY_US	 250000

static unsigned char rfid_rx_buf[RFID_RX_BUFF_SIZE];
static pthread_t rfid_thread;
static int card_present;
static rfid_card_t latest_rfid_id;
static enum error_codes_t link_state = e_rfid_no_responce;


int  rfid_id_to_str(rfid_card_t rfid_id, char* buf, int size)
{
	if (rfid_id > 0xFFFFFFFF)
		return snprintf(buf, size, "%014llX", (unsigned long long)rfid_id);
	else
		return snprintf(buf, size, "%08X", (unsigned int)rfid_id);
}

rfid_card_t str_to_rfid_id(const char* buf)
{
	rfid_card_t ret;

	if (!buf)
		return 0;

	if ( sscanf(buf, "%014llX", &ret) == 1 )
		return ret;

	if ( sscanf(buf, "%08llX", &ret) == 1 )
		return ret;

	if ( sscanf(buf, "%014llx", &ret) == 1 )
		return ret;

	if ( sscanf(buf, "%08llx", &ret) == 1 )
		return ret;

	syslog(LOG_ERR, "%s wrong rfid id %s", __func__, buf);
	return 0;
}

int package_hexdump(const char * packet, int size)
{
	int i;

	if (size <= 0)
		return -1;

	char *syslog_buf = malloc(size*6);

	if (!syslog_buf)
		return -1;

	syslog_buf[0] = 0;
	for (i = 0; i< size; i++) {
		char buf[6];
		sprintf(buf, "0x%02x ", rfid_rx_buf[i]);
		strcat(syslog_buf, buf);
	}

	syslog(LOG_DEBUG, "dump[%d] %s", size, syslog_buf);

	free(syslog_buf);

	return 0;
}

static unsigned char calculate_checksum(const unsigned char* checksum, int len)
{
	unsigned char csum = 0;
	int i;

	for (i=0; i<len; i++) {
		csum^=checksum[i];
	}

	return csum;
}

static int parce_select_card_responce (void)
{
	unsigned char preamble = rfid_rx_buf[0];
	unsigned char len      = rfid_rx_buf[1];
	unsigned char cmd      = rfid_rx_buf[2];
	unsigned char status   = rfid_rx_buf[3];

	if (preamble != SL025_TO_HOST_PREAMBLE) {
		syslog(LOG_ERR, "wrong preamble from rfid dev");
		return -1;
	}

	if (cmd != SL025_CMD_SEL_CARD) {
		syslog(LOG_ERR, "wrong rfid cmd");
		return -1;
	}

	//check status
	if (status == SL025_ST_CSUM_ERR) {
		syslog(LOG_ERR, "ret csum error");
		return -1;
	} else if (status == SL025_ST_NO_TAG) {
		//syslog(LOG_DEBUG, "no tag");
		card_present = 0;
	} else if (status == SL025_ST_SUCCEED) {
		unsigned char card_type = rfid_rx_buf[len];

		if ( len == 8 &&
		    (card_type == MIRAFE_1K_4U ||
		     card_type == MIRAFE_4K_4U ||
		     card_type == MIRAFE_OTHER) )
		{
			card_present = 1;

			latest_rfid_id  = (rfid_card_t)rfid_rx_buf[4] << 24;
			latest_rfid_id |= (rfid_card_t)rfid_rx_buf[5] << 16;
			latest_rfid_id |= (rfid_card_t)rfid_rx_buf[6] << 8;
			latest_rfid_id |= (rfid_card_t)rfid_rx_buf[7];

			on_rfid_card(latest_rfid_id);

		} else if ( len == 11 &&
		           (card_type == MIRAFE_1K_7U ||
		            card_type == MIRAFE_UL_7U ||
		            card_type == MIRAFE_4K_7U ||
		            card_type == MIRAFE_DF_7U ||
		            card_type == MIRAFE_OTHER) )
		{
			card_present = 2;

			latest_rfid_id  = (rfid_card_t)(rfid_rx_buf[4]) << 48;
			latest_rfid_id |= (rfid_card_t)(rfid_rx_buf[5]) << 40;
			latest_rfid_id |= (rfid_card_t)(rfid_rx_buf[6]) << 32;
			latest_rfid_id |= (rfid_card_t)(rfid_rx_buf[7]) << 24;
			latest_rfid_id |= (rfid_card_t)(rfid_rx_buf[8]) << 16;
			latest_rfid_id |= (rfid_card_t)(rfid_rx_buf[9]) << 8;
			latest_rfid_id |= (rfid_card_t)(rfid_rx_buf[10]);

			on_rfid_card(latest_rfid_id);

		} else {
			//on_rfid_card(0); //handle bad card
			syslog(LOG_ERR, "unsupported card type 0x%02x", card_type);
			return -1;
		}

	} else {
		syslog(LOG_ERR, "unexpected status 0x%02x", status);
		return -1;
	}

	return 0;
}

enum error_codes_t get_rfid_error(void)
{
	if (link_state == e_rfid_no_responce)
		return e_rfid_no_responce;

	if (!card_present)
		return e_rfid_no_card;

	return e_no_error;
}

rfid_card_t get_latest_rfid(void)
{
	return latest_rfid_id;
}


int rfid_thread_create(void)
{
	int result = pthread_create(&rfid_thread, NULL, rfid_poll_thread, NULL);
	if (result != 0) {
		syslog(LOG_INFO, "Creating rfid thread %s", strerror(errno));
		return -1;
	}

	return 0;
}

int rfid_thread_stop(void)
{
	return pthread_join(rfid_thread, NULL);
}

void* rfid_poll_thread(void *arg)
{
	int ret, i;
	int rfid_fd = open_port(RFID_DEV, RFID_BAUD);
	ssize_t bytes_read;

	if (rfid_fd == -1)
		return NULL;

	while (1) {
		usleep(RFID_WAIT_DELAY_US);

		ret = query_port(rfid_fd, (char*)select_card, sizeof (select_card), (char*)rfid_rx_buf, RFID_RX_BUFF_SIZE, &bytes_read, RFID_POLL_DELAY_MS);

		if ( ret<=0 || !bytes_read) {
			link_state = e_rfid_no_responce;
			continue;
		} else {
			link_state = e_no_error;
		}

		unsigned char crc = calculate_checksum(rfid_rx_buf, bytes_read - 1);

		if (rfid_rx_buf[bytes_read-1] != crc) {
			syslog(LOG_INFO, "rfid wrong crc");
			continue;
		}

		//package_hexdump((char*)rfid_rx_buf, bytes_read);

		parce_select_card_responce();

		//syslog(LOG_INFO, "rfid ret[%d] 0x%08x", bytes_read, latest_rfid_id);

	}

	close_port(rfid_fd);

	return NULL;
}
