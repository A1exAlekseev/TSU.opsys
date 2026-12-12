obj-m += lab4.с

PWD := $(CURDIR)

all:
	make -C /lib/modules/$(shell uname -r)/build \
		M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build \
		M=$(PWD) clean
