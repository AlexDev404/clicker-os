#!/usr/bin/perl
# this tool generates a 'exports.c' file out of '.exports' dbm
# we assume we have a list of source files in ARGV.


dbmopen %kdsidl,"$ENV{CLICKER}/.kdsidl",0400
  or die "cannot open KDS/IDL binary database";

dbmopen %exports,".exports",0400 or 
  die "cannot open binary .exports";

my $outname=".exports";
$outname=$ENV{CMSYMBOLS_EXPORT_FILE} if 
  exists $ENV{CMSYMBOLS_EXPORT_FILE};

open OUT,">$outname.c" or die "cannot create exports.c";

my @files=@ARGV;


%all_services=();

print OUT <<___
/* THIS FILE HAS BEEN GENERATED AUTOMATICALLY
 * --- PLEASE DO NOT MODIFY ---
 * by: tools/misc/mkexports.pl (c) S. Martin 2004
 * on: @ARGV
 * 4 : $ENV{USER}\@$ENV{HOSTNAME}
___
  ;

print OUT " * at: ".scalar(localtime)."\n */\n";




foreach(@files) {
  &collect_services($_)
}

&write_services();

print OUT <<___
#define __EXPORTS_C
#include <sys/global.h>
#include <sys/kds.h>

struct kdefRegularClient {
  kdefClient _;
  char* null;
};

$defsvc

extern struct defsvc define_services;
extern kdefSyms export_symbols[];
extern kdefServer export_servers[];
extern struct kdefRegularClient define_clients[];
kdefModule moduleLinkInfos={
  magic:{'L','I','N','K'},
  svc:  (kdefService*) &define_services,
  syms: export_symbols,
  srv:  export_servers,
  clients: (kdefClient*) define_clients,
};
___
  ;

#declare clients, etc.

print OUT "\n\n";


foreach(@files) {
  &write_implements($_);
}

print OUT "\n\n";
@all_clients=();

foreach(@files) {
  &write_clients($_);
}
{
  local $"="\n";
  print OUT "struct kdefRegularClient define_clients[]={\n";
  print OUT "@all_clients\n{}\n};\n";
}

print OUT $valsvc;

print OUT "kdefServer export_servers[]={\n";
foreach(@files) {
  &write_servers($_);
}
print OUT "\n   {}\n};\n\n";

foreach (@files) {
  print OUT $exports{"decls-$_"};
}

print OUT "\n\nkdefSyms export_symbols[]={\n";
foreach (@files) {
  &write_symbols($_);
}
print OUT "   {KDSX_END}\n";

print OUT "\n};\n\n";
close OUT;

if ($exports{__target_filename}) {
  print STDERR "invoking mksyms for $exports{__target_filename}.sym\n";
  system 'perl', "$ENV{CLICKER}/tools/misc/mksyms.pl",
    $exports{__target_filename},
      "$ENV{CLICKER}/kernel/src/head/api/$exports{__target_filename}.sym",
	"$outname.c";
}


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
  local $"="\n";

  foreach $s (@servers) {
#    my $itf=1;
    my @interfaces=split /,/,$exports{$s};
    my @prefixes  =split /,/,$exports{"prefix-$s"};

    push @declarations, $exports{"details-decls-$s"};

    foreach $i (@interfaces) {
      my @methods=split /,/,$kdsidl{$i};
      my $nrmethods=$#methods+1;
      $i =~ /[^:]*:(.*)/;
      push @structure, "   kdefImplement h$imp;\n   kdefMethod m$imp\[$nrmethods];\n";
      push @value,     "   h$imp:\ { {name:\"$1\"}, $nrmethods}, m$imp:\{";
      foreach (@methods) {
	push @value,   "      {{name:\"$_\"}, proc: _$prefixes[0]_$_},";
	push @declarations, "kdsProcPtr _$prefixes[0]_$_;";
      }
      push @value,     "   },";
      shift @prefixes;
      $imp++;
    }

    print OUT "@declarations\nstruct {\n@structure\n kdefImplement end;\n} $s ={\n@value\nend:{}\n};\n";
  }
}

sub write_clients {
  my $filename=shift;
  my @clients =split /,/, $exports{"clients-$filename"};

  foreach $c (@clients) {
    push @all_clients, "   { {$exports{$c}}, NULL },";
    $exports{$c}=~ /([a-zA-Z0-9]+Client)$/;
    print OUT "extern kdsClient* $1;\n";
  }
}

# First, we will scan data for each input file, collecting service
# name into one single hash. That hash knows the interface requested
# for each service.
sub collect_services {
  my $filename=shift;
  my @services=split /,/, $exports{"service-$filename"};

  foreach (@services) {
    /([a-zA-Z0-9\.-]+):([a-zA-Z0-9-]+)/;
    my ($s,$i)=($1,$2);
    $all_services{$s}={} if !exists $all_services{$s};
    $all_services{$s}->{$i}=$_;
  }
}

# now that we have all the service names, we can proceed.
# we retrieve policy (if any) and interfaces descriptions for the
# service.
sub write_services {
  my $filename=shift;
  my @services=keys %all_services;
  my @structure=();
  my @values=();
  my $svc=1;

  foreach $s (@services) {
    my $itf=1;
    my $policy=$kdsidl{"policy-$s"};

    $policy='default' if !$policy;
    push @structure, "   kdefService h$svc;";
    push @values,    "   h$svc\: { name:\"$s\", policy:\"$policy\", ".(keys %{$all_services{$s}})."},";

    foreach $i (keys %{$all_services{$s}}) {
      my $base=$kdsidl{"base-$s:$i"};

      push @structure, "    kdefInterface i$svc\_$itf;";
      push @values,    "    i$svc\_$itf : {\"$i\", ".($base?"\"$base\"":'NULL')." },";
      my @methods=split /,/,$kdsidl{"$s:$i"};

      # recurse through the description of base interfaces
      # and arranges the methods list so that top-level interface appears first.
      while ($base) {
	unshift @methods,split /,/,$kdsidl{"$s:$base"};
	$base=$kdsidl{"base-$s:$base"};
      }
      push @structure, "    char* m$svc\_$itf\[".(2+$#methods)."];";
      
      my $methods= join "\",\"", @methods;
      push @values,    "    m$svc\_$itf : {\"$methods\",NULL},";
      $itf++;
    }
    $svc++;
  }

  local $"="\n";
  $defsvc="struct defsvc {\n@structure\n  kdefService end;\n};\n\n";
  $valsvc="struct defsvc define_services={\n@values\n  end: {}\n};\n\n";
    
}


sub write_servers {
  my $filename=shift;
  my @servers=split /,/,$exports{"servers-$filename"};
  
  foreach $s (@servers) {
    $s or next;
    $exports{$s}=~/([a-zA-Z0-9\.-]+):([a-zA-Z0-9-]+)/;
    print OUT "{id:{name:\"$s\"}, service:{name:\"$1\"}, ";
    print OUT $exports{"details-$s"}.", " if $exports{"details-$s"};
    print OUT " imps: (kdefImplement*) & $s},\n";
  }
}

sub write_symbols {
  my $filename=shift;

  print OUT $exports{"symbols-$filename"};
  print OUT ",\n" if $exports{"symbols-$filename"};
};
