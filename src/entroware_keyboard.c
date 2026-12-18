/*!
 * Copyright (c) 2018-2020 TUXEDO Computers GmbH <tux@tuxedocomputers.com>
 *
 * This file is part of entroware-platform.
 *
 * entroware-platform is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This software is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this software.  If not, see <https://www.gnu.org/licenses/>.
 */
#define pr_fmt(fmt) "entroware_keyboard" ": " fmt

#include "entroware_keyboard_common.h"
#include "clevo_keyboard.h"
#include "uniwill_keyboard.h"
#include <linux/mutex.h>
#include <asm/cpu_device_id.h>
#include <asm/intel-family.h>
#include <linux/mod_devicetable.h>

MODULE_AUTHOR("Entroware <dev@entroware.com>");
MODULE_DESCRIPTION("Entroware Keyboard Driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("3.2.9");

static DEFINE_MUTEX(entroware_keyboard_init_driver_lock);

// static struct entroware_keyboard_driver *driver_list[] = { };

static int entroware_input_init(const struct key_entry key_map[])
{
	int err;

	entroware_input_device = input_allocate_device();
	if (unlikely(!entroware_input_device)) {
		ENTROWARE_ERROR("Error allocating input device\n");
		return -ENOMEM;
	}

	entroware_input_device->name = "Entroware Keyboard";
	entroware_input_device->phys = DRIVER_NAME "/input0";
	entroware_input_device->id.bustype = BUS_HOST;
	entroware_input_device->dev.parent = &entroware_platform_device->dev;

	if (key_map != NULL) {
		err = sparse_keymap_setup(entroware_input_device, key_map, NULL);
		if (err) {
			ENTROWARE_ERROR("Failed to setup sparse keymap\n");
			goto err_free_input_device;
		}
	}

	err = input_register_device(entroware_input_device);
	if (unlikely(err)) {
		ENTROWARE_ERROR("Error registering input device\n");
		goto err_free_input_device;
	}

	return 0;

err_free_input_device:
	input_free_device(entroware_input_device);

	return err;
}

struct platform_device *entroware_keyboard_init_driver(struct entroware_keyboard_driver *ek_driver)
{
	int err;
	struct platform_device *new_platform_device = NULL;

	ENTROWARE_DEBUG("init driver start\n");

	mutex_lock(&entroware_keyboard_init_driver_lock);

	if (!IS_ERR_OR_NULL(entroware_platform_device)) {
		// If already initialized, don't proceed
		ENTROWARE_DEBUG("platform device already initialized\n");
		goto init_driver_exit;
	} else {
		// Otherwise, attempt to initialize structures
		ENTROWARE_DEBUG("create platform bundle\n");
		new_platform_device = platform_create_bundle(
			ek_driver->platform_driver, ek_driver->probe, NULL, 0, NULL, 0);

		entroware_platform_device = new_platform_device;

		if (IS_ERR_OR_NULL(entroware_platform_device)) {
			// Normal case probe failed, no init
			goto init_driver_exit;
		}

		ENTROWARE_DEBUG("initialize input device\n");
		if (ek_driver->key_map != NULL) {
			err = entroware_input_init(ek_driver->key_map);
			if (unlikely(err)) {
				ENTROWARE_ERROR("Could not register input device\n");
				ek_driver->input_device = NULL;
			} else {
				ENTROWARE_DEBUG("input device registered\n");
				ek_driver->input_device = entroware_input_device;
			}
		}

		current_driver = ek_driver;
	}

init_driver_exit:
	mutex_unlock(&entroware_keyboard_init_driver_lock);
	return new_platform_device;
}
EXPORT_SYMBOL(entroware_keyboard_init_driver);

static void __exit entroware_input_exit(void)
{
	if (unlikely(!entroware_input_device)) {
		return;
	}

	input_unregister_device(entroware_input_device);
	{
		entroware_input_device = NULL;
	}
}

void entroware_keyboard_remove_driver(struct entroware_keyboard_driver *ek_driver)
{
	bool specified_driver_differ_from_used =
		ek_driver != NULL && 
		(
			strcmp(
				ek_driver->platform_driver->driver.name,
				current_driver->platform_driver->driver.name
			) != 0
		);

	if (specified_driver_differ_from_used)
		return;

	ENTROWARE_DEBUG("entroware_input_exit()\n");
	entroware_input_exit();
	ENTROWARE_DEBUG("platform_device_unregister()\n");
	if (!IS_ERR_OR_NULL(entroware_platform_device)) {
		platform_device_unregister(entroware_platform_device);
		entroware_platform_device = NULL;
	}
	ENTROWARE_DEBUG("platform_driver_unregister()\n");
	if (!IS_ERR_OR_NULL(current_driver)) {
		platform_driver_unregister(current_driver->platform_driver);
		current_driver = NULL;
	}

}
EXPORT_SYMBOL(entroware_keyboard_remove_driver);


static const struct dmi_system_id entroware_dmi_string_match[] __initconst = {
	{
		.matches = {
			DMI_MATCH(DMI_SYS_VENDOR, "Entroware"),
		},
	},

	{ }
};

static int __init entroware_keyboard_init(void)
{
	ENTROWARE_INFO("module init\n");

	if (!(dmi_check_system(entroware_dmi_string_match))) {
		return -ENODEV;
	}

	return 0;
}

static void __exit entroware_keyboard_exit(void)
{
	ENTROWARE_INFO("module exit\n");

	if (entroware_platform_device != NULL)
		entroware_keyboard_remove_driver(NULL);
}

module_init(entroware_keyboard_init);
module_exit(entroware_keyboard_exit);
