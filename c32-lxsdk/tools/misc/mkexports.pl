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


foreach(@files) {
  &write_implements($_);
}


print OUT "kdefRegularClient define_clients[]={\n";
foreach(@files) {
  &write_clients($_);
}
print OUT "\n};\n";


# we have one 'implement' entry per server. It may contain any number
# of kdefImplement 'structures' and we need to compute how many they are,
# with how many methods, etc in order to create a 'template' structure
# that we then fill in.

# .exports{implements-<file>} will contain a list servers tags.
# each {server-name} is a list of service:interface names that we implement
# .exports{prefix-<servername>} contains the list of prefixes as defined for
# interfaces used by a given server.

sub write_implements {
  my $filename=shift;
  my @servers=split /,/,$exports{"servers-$filename"};
  my @structure=();
  my @value=();
  my @declarations=();
  my $imp=1;

  foreach $s (@servers) {
    my $itf=1;
    my @interfaces=split /,/,$exports{$s};
    my @prefixes  =split /,/,$exports{"prefix-$s"};

    foreach $i (@interfaces) {
      my @methods=split /,/,$kdsidl{$i};
      my $nrmethods=$#methods+1;
      push @structure, "   kdefImplement h$imp;\n   kdefMethod m$imp\[$nrmethods];\n";
      push @value,     "   h$imp:\ { {name:\"$i\"}, $nrmethods, {";
      foreach (@methods) {
	push @value,   "      {{name:\"$_\"}, proc: _$prefixes[0]_$_},";
	push @declarations, "kdsProcPtr _$prefixes[0]_$_;";
      }
      shift @prefixes;
    }

    local $"="\n";
    print OUT "@declarations\nstruct {\n@structure}$s={\n@value};\n";
  }
}

sub write_clients {

}
