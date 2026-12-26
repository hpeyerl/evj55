// Wi-Fi OTA.  See ota.h.  espota upload:  pio run -t upload --upload-port chassis-ecu.local
#include <Arduino.h>
#include "ota.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif
#if __has_include(<secrets/secrets.h>)	/* $HOME/.config/secrets, overrides */
#include <secrets/secrets.h>
#endif

#if defined(STA_SSID) && defined(STA_PASSWORD) && defined(OTA_PASSWORD)
#include <WiFi.h>
#include <ArduinoOTA.h>

#ifndef OTA_HOSTNAME
#define OTA_HOSTNAME	OTA_HOSTNAME_DEFAULT
#endif

static ota_start_fn on_start;
static bool wifi_on, ota_up;
static uint32_t t_allowed;

void
ota_init(ota_start_fn fn)
{
	on_start = fn;
	WiFi.mode(WIFI_OFF);
}

static void
radio_on(void)
{
	WiFi.mode(WIFI_STA);
	WiFi.setHostname(OTA_HOSTNAME);
	WiFi.begin(STA_SSID, STA_PASSWORD);
	wifi_on = true;
	Serial.println("ota: Wi-Fi on");
}

static void
radio_off(void)
{
	if (ota_up)
		ArduinoOTA.end();
	ota_up = false;
	WiFi.disconnect(true);
	WiFi.mode(WIFI_OFF);
	wifi_on = false;
	Serial.println("ota: Wi-Fi off");
}

void
ota_poll(uint32_t now, bool allowed)
{
	if (allowed)
		t_allowed = now;
	if (!wifi_on) {
		if (allowed)
			radio_on();
		return;
	}
	if (now - t_allowed >= OTA_OFF_DELAY_MS) {
		radio_off();
		return;
	}
	if (!ota_up && WiFi.status() == WL_CONNECTED) {
		ArduinoOTA.setHostname(OTA_HOSTNAME);
		ArduinoOTA.setPassword(OTA_PASSWORD);
		ArduinoOTA.onStart([]() {
			Serial.println("ota: flash start");
			if (on_start != NULL)
				on_start();
		});
		ArduinoOTA.onEnd([]() { Serial.println("ota: done, rebooting"); });
		ArduinoOTA.onError([](ota_error_t e) { Serial.printf("ota: error %u\n", e); });
		ArduinoOTA.begin();
		ota_up = true;
		Serial.printf("ota: ready at %s (%s.local)\n",
		    WiFi.localIP().toString().c_str(), OTA_HOSTNAME);
	}
	if (ota_up)
		ArduinoOTA.handle();
}

bool
ota_active(void)
{
	return wifi_on;
}

#else	// no credentials: OTA compiled out

void
ota_init(ota_start_fn fn)
{
	(void)fn;
}

void
ota_poll(uint32_t now, bool allowed)
{
	(void)now;
	(void)allowed;
}

bool
ota_active(void)
{
	return false;
}

#endif
