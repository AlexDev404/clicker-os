#
# don't forget to set CLICKER = current directory

all: _tools _kernel
	@ echo "all done :)"
_tools:
	@ echo "re-building tools"
	@ $(MAKE) -C tools all
_kernel:
	@ echo "re-building kernel & modules"
	@ $(MAKE) -C kernel all

clean: 
	@ $(MAKE) -C tools clean
	@ $(MAKE) -C kernel clean
