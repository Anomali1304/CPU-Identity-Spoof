// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kprobes.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/string.h>

#define TRACK_SLOTS 64
#define CPU_PART_A55 0xD05
#define TARGET_CPU 6

struct cpuinfo_track {
	struct task_struct *task;
	int processor;
};

static struct cpuinfo_track tracks[TRACK_SLOTS];
static DEFINE_SPINLOCK(tracks_lock);
static struct kprobe seq_printf_kp;

static unsigned int track_hash(const struct task_struct *task)
{
	return ((unsigned long)task >> 4) % TRACK_SLOTS;
}

static void set_processor(struct task_struct *task, int processor)
{
	unsigned long flags;
	unsigned int i, slot = track_hash(task);

	spin_lock_irqsave(&tracks_lock, flags);
	for (i = 0; i < TRACK_SLOTS; i++) {
		unsigned int index = (slot + i) % TRACK_SLOTS;

		if (!tracks[index].task || tracks[index].task == task) {
			tracks[index].task = task;
			tracks[index].processor = processor;
			break;
		}
	}
	spin_unlock_irqrestore(&tracks_lock, flags);
}

static int get_processor(struct task_struct *task)
{
	unsigned long flags;
	unsigned int i, slot = track_hash(task);
	int processor = -1;

	spin_lock_irqsave(&tracks_lock, flags);
	for (i = 0; i < TRACK_SLOTS; i++) {
		unsigned int index = (slot + i) % TRACK_SLOTS;

		if (tracks[index].task == task) {
			processor = tracks[index].processor;
			tracks[index].task = NULL;
			tracks[index].processor = -1;
			break;
		}
		if (!tracks[index].task)
			break;
	}
	spin_unlock_irqrestore(&tracks_lock, flags);
	return processor;
}

static int seq_printf_pre_handler(struct kprobe *p, struct pt_regs *regs)
{
	const char *fmt = (const char *)regs->regs[1];
	unsigned long arg = regs->regs[2];
	int cpu;

	if (!fmt)
		return 0;

	if (!strncmp(fmt, "processor\t: %d", 14)) {
		set_processor(current, (int)arg);
		return 0;
	}

	if (!strncmp(fmt, "CPU part\t: 0x%03x", 17)) {
		cpu = get_processor(current);
		if (cpu == TARGET_CPU)
			regs->regs[2] = CPU_PART_A55;
	}

	return 0;
}

static int __init cpu_identity_spoof_init(void)
{
	int ret;

	memset(tracks, 0, sizeof(tracks));
	seq_printf_kp.symbol_name = "seq_printf";
	seq_printf_kp.pre_handler = seq_printf_pre_handler;

	ret = register_kprobe(&seq_printf_kp);
	if (ret) {
		pr_err("cpu_identity_spoof: register_kprobe(seq_printf) failed: %d\n",
		       ret);
		return ret;
	}

	pr_info("cpu_identity_spoof: loaded; CPU%d CPU part is reported as 0x%03x\n",
		TARGET_CPU, CPU_PART_A55);
	return 0;
}

static void __exit cpu_identity_spoof_exit(void)
{
	unregister_kprobe(&seq_printf_kp);
	pr_info("cpu_identity_spoof: unloaded\n");
}

module_init(cpu_identity_spoof_init);
module_exit(cpu_identity_spoof_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anomali1304");
MODULE_DESCRIPTION("Reports CPU6 as Cortex-A55 in /proc/cpuinfo");
MODULE_VERSION("1.0");
