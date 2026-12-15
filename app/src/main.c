#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_event.h>
#include <zephyr/net/wifi_mgmt.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define WIFI_RETRY_DELAY K_SECONDS(5)
#define RSSI_PERIOD K_SECONDS(1)
#define BLINK_PERIOD_MS 500
#define BLINK_STACK_SIZE 1024
#define BLINK_PRIORITY 7

static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);

static struct net_mgmt_event_callback wifi_cb;
static struct net_mgmt_event_callback ipv4_cb;
static struct k_work_delayable wifi_connect_work;
static struct k_work_delayable rssi_work;

static void rssi_report(struct k_work *work)
{
	struct net_if *iface = net_if_get_first_wifi();
	struct wifi_iface_status status = {0};

	k_work_reschedule(&rssi_work, RSSI_PERIOD);

	if (iface == NULL ||
	    net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, iface, &status, sizeof(status))) {
		return;
	}

	if (status.state == WIFI_STATE_COMPLETED) {
		LOG_INF("RSSI: %d dBm", status.rssi);
	}
}

static void wifi_connect(struct k_work *work)
{
	struct net_if *iface = net_if_get_first_wifi();
	struct wifi_connect_req_params params = {
		.ssid = (const uint8_t *)CONFIG_APP_WIFI_SSID,
		.ssid_length = strlen(CONFIG_APP_WIFI_SSID),
		.psk = (const uint8_t *)CONFIG_APP_WIFI_PSK,
		.psk_length = strlen(CONFIG_APP_WIFI_PSK),
		.security = WIFI_SECURITY_TYPE_PSK,
		.band = WIFI_FREQ_BAND_UNKNOWN,
		.channel = WIFI_CHANNEL_ANY,
		.mfp = WIFI_MFP_OPTIONAL,
	};

	if (iface == NULL) {
		LOG_ERR("No Wi-Fi interface");
		return;
	}

	LOG_INF("Connecting to %s", CONFIG_APP_WIFI_SSID);

	int ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &params, sizeof(params));

	if (ret) {
		LOG_ERR("Connect request failed: %d", ret);
		k_work_reschedule(&wifi_connect_work, WIFI_RETRY_DELAY);
	}
}

static void wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t event,
			       struct net_if *iface)
{
	switch (event) {
	case NET_EVENT_WIFI_CONNECT_RESULT: {
		const struct wifi_status *status = cb->info;

		if (status->status) {
			LOG_WRN("Connection failed (%d), retrying", status->status);
			k_work_reschedule(&wifi_connect_work, WIFI_RETRY_DELAY);
		} else {
			LOG_INF("Wi-Fi connected");
		}
		break;
	}
	case NET_EVENT_WIFI_DISCONNECT_RESULT:
		LOG_WRN("Wi-Fi disconnected, retrying");
		k_work_reschedule(&wifi_connect_work, WIFI_RETRY_DELAY);
		break;
	default:
		break;
	}
}

static void ipv4_event_handler(struct net_mgmt_event_callback *cb, uint64_t event,
			       struct net_if *iface)
{
	if (event == NET_EVENT_IPV4_ADDR_ADD) {
		char buf[NET_IPV4_ADDR_LEN];

		LOG_INF("IPv4 address: %s",
			net_addr_ntop(AF_INET, &iface->config.ip.ipv4->unicast[0].ipv4.address.in_addr,
				      buf, sizeof(buf)));
	}
}

static void blink_thread(void *p1, void *p2, void *p3)
{
	if (!gpio_is_ready_dt(&led)) {
		LOG_ERR("LED GPIO not ready");
		return;
	}

	int ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);

	if (ret < 0) {
		LOG_ERR("LED configure failed: %d", ret);
		return;
	}

	while (1) {
		gpio_pin_toggle_dt(&led);
		LOG_INF("tick %u", k_uptime_get_32());
		k_msleep(BLINK_PERIOD_MS);
	}
}

K_THREAD_DEFINE(blink_tid, BLINK_STACK_SIZE, blink_thread, NULL, NULL, NULL,
		BLINK_PRIORITY, 0, 0);

int main(void)
{
	LOG_INF("Hello from %s", CONFIG_BOARD_TARGET);

	net_mgmt_init_event_callback(&wifi_cb, wifi_event_handler,
				     NET_EVENT_WIFI_CONNECT_RESULT |
				     NET_EVENT_WIFI_DISCONNECT_RESULT);
	net_mgmt_add_event_callback(&wifi_cb);
	net_mgmt_init_event_callback(&ipv4_cb, ipv4_event_handler, NET_EVENT_IPV4_ADDR_ADD);
	net_mgmt_add_event_callback(&ipv4_cb);

	k_work_init_delayable(&wifi_connect_work, wifi_connect);
	k_work_schedule(&wifi_connect_work, K_SECONDS(1));
	k_work_init_delayable(&rssi_work, rssi_report);
	k_work_schedule(&rssi_work, RSSI_PERIOD);

	return 0;
}
