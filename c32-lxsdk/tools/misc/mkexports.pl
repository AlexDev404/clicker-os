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

# note: the service declaration will behave differently depending on whether
#  'recursive' appears in CMSYMBOLS_OPTIONS environment variable or not.
#  for instance, within the kernel, it's interesting to have base interface
#  declared automatically, while a module that just wants to use the interface
#  and expects base declarations to be already there might be happy with the
#  declaration of the sole interface it will use.

open OUT,">$outname.c" or die "cannot create exports.c";

my @files=@ARGV;

# this hash collects all the service declaration from the .export database. 
# In the database, services are grouped by source file and consist of a ,separated
# list of "path.to.service:interface"
# &collect_services() group this list on a by-service basis. 
# $all_services{service.name}->{itfname} contains the whole "path.to.service:interface"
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



@initializers=grep {/^init-/} keys %exports;
if (@initializers) {
  print STDERR "writing module init function for ". ($#initializers+1). 
    "initializers\n";

  foreach $f (@files) {
    foreach (split /@@@/,$exports{"init-decl-$f"}) {
      print OUT "$_\n" if defined;
    }
  }

  print OUT "kStatus init() {\n";
  foreach $f (@files) {
    foreach (split /@@@/,$exports{"init-$f"}) {
      print OUT "\tif (! $_ ) return FAIL;\n";
    }
  }
  print OUT "\treturn SUCCESS;\n}\n";
}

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
  my $imp=1;
  local $"="\n";

  foreach $s (@servers) {
    my @structure=();
    my @value=();
    my @declarations=();

    my @interfaces=split /,/,$exports{$s};
    my @prefixes  =split /,/,$exports{"prefix-$s"};
    my @methods=();
    push @declarations, $exports{"details-decls-$s"};

    foreach $i (@interfaces) {
      @methods=split /,/,$kdsidl{$i};
      $i =~ /([^:]*):(.*)/;
      my ($svc,$itf,$base)=($1,$2,$kdsidl{"base-$i"});

      print STDERR "(server $s) $i uses base '$base'\n"
	if $base;
      while ($base) {
	print STDERR "processing base interface $base for server $s $i\n";
	unshift @methods,split /,/,$kdsidl{"$svc:$base"};
	$base=$kdsidl{"base-$svc:$base"};
      }

      my $nrmethods=$#methods+1;
      push @structure, "   kdefImplement h$imp;\n   kdefMethod m$imp\[$nrmethods];\n";
      push @value,     "   h$imp:\ { {name:\"$2\"}, $nrmethods}, m$imp:\{";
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


%all_clients;

# !! note: we should make sure that we won't have several declaration for the same
#    target variable. I dunno what i'd actually do but i guess it won't be good :(

sub write_clients {
  my $filename=shift;
  my @clients =split /,/, $exports{"clients-$filename"};

  foreach $c (@clients) {
    next if exists $all_clients{$c};
    push @all_clients, "   { {$exports{$c}}, NULL },";
    $exports{$c}=~ /([a-zA-Z0-9]+Client)$/;
    print OUT "extern kdsClient* $1;\n";
    $all_clients{$c}=$c;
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
    print STDERR "[mkexport] policy for $s is '$policy'\n" 
      if $policy ne 'default';

    $policy='default' if !$policy;
    push @structure, "   kdefService h$svc;";

    # from the collection of interfaces in $all_services{$s}, we need to extract a list
    # of interfaces we will declare (recursing base classes if needed).
    my @interfaces=();
    if (!($ENV{CMSYMBOLS_OPTIONS}=~/recursive/)) {
      #print STDERR "services recursion disabled by CMSYMBOLS_OPTIONS\n";
      @interfaces=(keys %{$all_services{$s}});
    } else {
      foreach $i (keys %{$all_services{$s}}) {
	$all_services{$s}->{$i} eq 'auto' and next;
	push @interfaces,$i;
	my $base=$kdsidl{"base-$s:$i"};
	while ($base) {
	  $all_services{$s}->{$base}='auto';
	  unshift @interfaces,$base;
	  $base=$kdsidl{"base-$s:$base"};
	}
      }
    }

    push @values,    "   h$svc\: { name:\"$s\", policy:\"$policy\", ".
      ($#interfaces+1)."},";
    
    
    
    foreach $i (@interfaces) {
      my $base=$kdsidl{"base-$s:$i"};
      
      push @structure, "    kdefInterface i$svc\_$itf;";
      push @values,    "    i$svc\_$itf : {\"$i\", ".($base?"\"$base\"":'NULL')." },";
      my @methods=split /,/,$kdsidl{"$s:$i"};
      
      # recurse through the description of base interfaces
      # and arranges the methods list so that top-level interface appears first.
      # note that we will *only* do that if we aren't declaring services recursively
      if (!($ENV{CMSYMBOLS_OPTIONS}=~/recursive/)) {
	while ($base) {
	  unshift @methods,split /,/,$kdsidl{"$s:$base"};
	  $base=$kdsidl{"base-$s:$base"};
	}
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
