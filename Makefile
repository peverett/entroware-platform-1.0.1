obj-m += entroware_keyboard.o clevo_wmi.o clevo_acpi.o
entroware_keyboard-y := src/entroware_keyboard.o
clevo_wmi-y := src/clevo_wmi.o
clevo_acpi-y := src/clevo_acpi.o

KDIR := /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C "$(KDIR)" M="$(PWD)" modules

clean:
	$(MAKE) -C "$(KDIR)" M="$(PWD)" clean

install:
	$(MAKE) -C "$(KDIR)" M="$(PWD)" modules_install

