#!/usr/bin/perl
# this tool generates a 'exports.c' file out of '.exports' dbm
# we assume we have a list of source files in ARGV.


dbmopen %kdsidl,"$ENV{CLICKER}/.kdsidl",0444
  or die "cannot open KDS/IDL binary database";

dbmopen %exports,".exports",0444 or 
  die "cannot open binary .exports";

open OUT,">exports.c" or die "cannot create exports.c";

my @files=@ARGV;

print OUT <<___
#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>

struct kdefRegularClient {
  kdefClient _;
  char* null;
};

extern kdefService define_services[];
extern kdefSyms export_symbols[];
extern kdefServer export_servers[];
extern struct kdefRegularClient define_clients[];
kdefModule moduleLinkInfos={
  magic:{'L','I','N','K'},
  svc:  define_services,
  syms: export_symbols,
  srv:  export_servers,
  clients: (kdefClient*) define_clients,
};
___
  ;

#declare clients, etc.

print OUT "kdefRegularClient define_clients[]={\n";
foreach(@files) {
  &write_clients($_);
}
print OUT "\n};\n";

foreach(@files) {
  &write_implements($_);
}


# we have one 'implement' entry per server. It may contain any number
# of kdefImplement 'structures' and we need to compute how many they are,
# with how many methods, etc in order to create a 'template' structure
# that we then fill in.

# .exports: {implements-<file>} will contain a list servers tags.
# each {server-name} is a list of service:interface names that we implement

sub write_implements {
  my $filename=shift;
  my @servers=split /,/,$exports{"servers-$filename"};
  my @structure=();
  my @value=();
  my $imp=1;
  
  foreach $s (@servers) {
    my $itf=1;
    my @interfaces=split /,/,$exports{$s};

    foreach $i (@interfaces) {
      my @methods=split /,/,$kdsidl{$i};
      my $nrmethods=$#methods;
      push @structure,<<___
     kdefImplement h$imp;
     kdefMethod    m$imp[$nrmethods];
___
	;
      push @value,<<___
      h$imp: {
___
	;
  }
}
