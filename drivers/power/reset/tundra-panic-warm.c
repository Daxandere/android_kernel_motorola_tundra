// SPDX-License-Identifier: GPL-2.0-only
/*
 * tundra-panic-warm: switch to warm reset only on kernel panic.
 *
 * A warm PSCI/SCM reset leaves the PM8350B Type-C block latched sink-only
 * (no VBUS out, stopping USB DAC, hub, DisplayPort Alt Mode and 68W PD), so
 * normal restarts use the arm64 default (cold) with reboot=warm removed from
 * CONFIG_CMDLINE.
 *
 * On panic, this atomic panic_notifier_list callback forces reboot_mode to
 * REBOOT_WARM (only an enum assignment, no sleeping or allocation) so that
 * qcom_scm and PSCI restart handlers in the emergency_restart() path preserve
 * DDR contents for ramoops. Watchdog bites and hard hangs bypass panic
 * notifiers and therefore do not retain ramoops.
 */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/panic_notifier.h>
#include <linux/reboot.h>

static int tundra_panic_warm_notify(struct notifier_block *nb,
				    unsigned long action, void *data)
{
	/*
	 * panic=5 reaches emergency_restart() after panic notifiers. A warm
	 * reset preserves ramoops. Watchdog resets and hard hangs do not run
	 * this notifier and are intentionally outside this policy.
	 */
	reboot_mode = REBOOT_WARM;
	return NOTIFY_DONE;
}

static struct notifier_block tundra_panic_warm_nb = {
	.notifier_call = tundra_panic_warm_notify,
	.priority = 255,
};

static int __init tundra_panic_warm_init(void)
{
	return atomic_notifier_chain_register(&panic_notifier_list,
					     &tundra_panic_warm_nb);
}
device_initcall(tundra_panic_warm_init);

MODULE_LICENSE("GPL");
