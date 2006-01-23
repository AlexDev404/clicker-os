#
# don't forget to set CLICKER = current directory



all: _tools _kernel _servers _infos
	@ echo "all done :)"

include infos.$(OSTYPE)

_tools:
	@ echo "re-building tools"
	@ $(MAKE) -C tools all
_kernel:
	@ echo "compiler $CC (gcc 2.95.3 expected)"
	@ $(CC) -v
	@ echo "building with $(MAKE) (GNU make 3.80 expected)"
	@ $(MAKE) -v
	@ echo "re-building kernel & modules"
	@ $(MAKE) -C kernel all

_servers:
	@ echo "re-building servers"
	@ $(MAKE) -C servers/video all
	@ $(MAKE) -C kernel/disk all

clean: _infos_clean
	@ $(MAKE) -C kernel clean
	@ $(MAKE) -C tools clean


menu:
	@ echo "refreshing menus"
	@ cd kernel/src ; ls -lX | mmaker $(CLICKER)/kernel "src" --recursive