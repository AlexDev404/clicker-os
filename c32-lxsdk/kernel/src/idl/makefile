include ../makefile.$(OSTYPE)
IDLfiles=$(wildcard *.idl)
APIfiles=$(subst .idl,.api,$(patsubst %,$(srcpath)/src/head/api/%,$(IDLfiles)))

all: api

api: $(APIfiles)
	@echo ".api generated for $(APIfiles)"

$(srcpath)/src/head/api/%.api: %.idl $(toolpath)/misc/tidy.pl
	@ perl $(toolpath)/misc/tidy.pl $@ $< 

clean:
	$(cleanbackup)
	@echo "cleaning .api is /head/api's duty"