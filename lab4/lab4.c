#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/mutex.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>

#define PROC_NAME "tsulab"
#define MAX_WORKS 4

static struct workqueue_struct *queue;
static LIST_HEAD(work_list);
static DEFINE_MUTEX(work_mutex);
static struct proc_dir_entry *proc_entry;

struct lab_work {
	struct work_struct work;
	struct list_head list;
	unsigned int id;
	unsigned int stages;
	unsigned int completed;
};

static ssize_t proc_read(struct file *file, char __user *buf, size_t count, loff_t *pos)
{
	char buffer[128];
	int len;
	unsigned long uptime_sec;

	if (*pos > 0)
		return 0;

	uptime_sec = jiffies / HZ;
	len = snprintf(buffer, sizeof(buffer),
		       "System uptime: %lu seconds\nWorks in queue handled via private workqueue\n",
		       uptime_sec);

	if (copy_to_user(buf, buffer, len))
		return -EFAULT;

	*pos = len;
	return len;
}

static const struct proc_ops proc_fops = {
	.proc_read = proc_read,
};

static void lab_work_handler(struct work_struct *work)
{
	struct lab_work *item = container_of(work, struct lab_work, work);
	unsigned int stage;

	pr_info("tsulab: work %u started (%u stages)\n", item->id, item->stages);

	for (stage = 0; stage < item->stages; stage++) {
		pr_info("tsulab: work %u: stage %u/%u\n",
			item->id, stage + 1, item->stages);
		msleep(1000);
		item->completed = stage + 1;
	}

	pr_info("tsulab: work %u finished all %u stages\n", item->id, item->stages);
}

static int __init tsulab_init(void)
{
	int i;
	struct lab_work *item;

	printk(KERN_INFO "Welcome to the Tomsk State University\n");

	queue = alloc_workqueue("tsulab_queue", WQ_UNBOUND, 2);
	if (!queue) {
		printk(KERN_ERR "tsulab: failed to create workqueue\n");
		return -ENOMEM;
	}

	proc_entry = proc_create(PROC_NAME, 0444, NULL, &proc_fops);
	if (!proc_entry) {
		destroy_workqueue(queue);
		printk(KERN_ERR "tsulab: failed to create /proc/%s\n", PROC_NAME);
		return -ENOMEM;
	}

	for (i = 0; i < MAX_WORKS; i++) {
		item = kmalloc(sizeof(*item), GFP_KERNEL);
		if (!item) {
			printk(KERN_ERR "tsulab: kmalloc failed for work %d\n", i);
			continue;
		}

		item->id = i + 1;
		get_random_bytes(&item->stages, sizeof(item->stages));
		item->stages = (item->stages % 4) + 2;
		item->completed = 0;

		INIT_WORK(&item->work, lab_work_handler);

		mutex_lock(&work_mutex);
		list_add_tail(&item->list, &work_list);
		mutex_unlock(&work_mutex);

		queue_work(queue, &item->work);
		pr_info("tsulab: queued work %u with %u stages\n", item->id, item->stages);
	}

	return 0;
}

static void __exit tsulab_exit(void)
{
	struct lab_work *item, *tmp;

	if (proc_entry)
		proc_remove(proc_entry);

	if (queue) {
		flush_workqueue(queue);
		destroy_workqueue(queue);
	}

	mutex_lock(&work_mutex);
	list_for_each_entry_safe(item, tmp, &work_list, list) {
		list_del(&item->list);
		pr_info("tsulab: work %u completed %u/%u stages\n",
			item->id, item->completed, item->stages);
		kfree(item);
	}
	mutex_unlock(&work_mutex);

	printk(KERN_INFO "Tomsk State University forever!\n");
	printk(KERN_INFO "tsulab: all works completed, workqueue destroyed\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("TSU Student");
MODULE_DESCRIPTION("Lab 4 module - workqueue long works - Tomsk State University");
