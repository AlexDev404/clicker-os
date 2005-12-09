all: 
	@echo "tools.misc.*"
	@ $(MAKE) -C misc all
#	@echo "tools.slang.*"
#	@ $(MAKE) -C slang all
	@echo "tools.pmk"
	@ $(MAKE) -C pmk all
	@echo "tools.modmaker"
	@ $(MAKE) -C modmakr2 all
	@echo "tools.asm"
	@ $(MAKE) -C asm all
	@echo "tools:done"

clean:
	@ $(MAKE) -C misc clean
	@ $(MAKE) -C slang clean
	@ $(MAKE) -C pmk clean
	@ $(MAKE) -C modmakr2 clean
	@ $(MAKE) -C asm clean

info:
	echo $(DJDIR)
