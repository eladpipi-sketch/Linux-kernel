# day05: "make" builds myinit, a PID 1 in C++, and adds it to the VM's initramfs.
# Then boot with: ~/os/lab/setup/run.sh rdinit=/myinit
all: myinit
	cp myinit ~/os/vm/rootfs/myinit
	cd ~/os/vm/rootfs && find . | cpio -o -H newc --quiet | gzip > ~/os/vm/initramfs.cpio.gz

myinit: myinit.cpp
	g++ -std=c++14 -Wall -O2 -static -o $@ $<

clean:
	rm -f myinit
