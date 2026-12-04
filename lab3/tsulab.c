#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>

#define PROC_NAME "tsulab"

static struct proc_dir_entry *proc_entry;

static ssize_t proc_read(struct file *file, char __user *buf, size_t count, loff_t *pos)
{
    char buffer[128];
    int len;
    unsigned long uptime_sec;

    if (*pos > 0)
        return 0;

    uptime_sec = jiffies / HZ;
    len = snprintf(buffer, sizeof(buffer),
                   "System uptime: %lu seconds\n", uptime_sec);

    if (copy_to_user(buf, buffer, len))
        return -EFAULT;

    *pos = len;
    return len;
}

static const struct proc_ops proc_fops = {
    .proc_read = proc_read,
};

static int __init tsulab_init(void)
{
    printk(KERN_INFO "Welcome to the Tomsk State University\n");

    proc_entry = proc_create(PROC_NAME, 0444, NULL, &proc_fops);
    if (!proc_entry) {
        printk(KERN_ERR "Failed to create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }

    return 0;
}

static void __exit tsulab_exit(void)
{
    proc_remove(proc_entry);
    printk(KERN_INFO "Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("TSU Student");
MODULE_DESCRIPTION("Lab 3 module - Tomsk State University");