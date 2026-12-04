obj-m += tsulab.o

KDIR := /home/weesk/WSL2-Linux-Kernel

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean