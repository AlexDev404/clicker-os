include ../makefile.$(OSTYPE)
IDLfiles=$(wildcard *.idl)
APIfiles=$(patsubst %.idl,../head/api/%.api,$(IDLfiles))

all: api

api: $(APIfiles)
	@echo ".api generated for $(APIfiles)"

../head/api/%.api: %.idl $(toolpath)/misc/tidy.pl
	@ echo "converting $< --> $@"
	@ perl $(toolpath)/misc/tidy.pl $@ $< 

debug:
	@echo "IDL files are $(IDLfiles)"
	@echo "API files are $(APIfiles)"

clean:
	$(cleanbackup)
	@echo "cleaning .api is /head/api's duty"