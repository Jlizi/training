.PHONY: all clean install uninstall services

all: services

services:
	$(MAKE) -C services/telematic
	$(MAKE) -C services/diagnostic
	$(MAKE) -C services/sensor
	$(MAKE) -C services/sensor/lib
	$(MAKE) -C clients

clean:
	$(MAKE) -C services/telematic clean
	$(MAKE) -C services/diagnostic clean
	$(MAKE) -C services/sensor clean
	$(MAKE) -C services/sensor/lib clean
	$(MAKE) -C clients clean
	rm -f common/*.o

install:
	$(MAKE) -C services/telematic install
	$(MAKE) -C services/diagnostic install
	$(MAKE) -C services/sensor install
	$(MAKE) -C services/sensor/lib install
	install -d /etc/vehicle
	install -m 644 config/*.conf /etc/vehicle/
	install -m 644 systemd/*.service /etc/systemd/system/
	systemctl daemon-reload