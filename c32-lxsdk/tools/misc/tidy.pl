#!/usr/bin/perl
#
# anything that is out of an "interface" block is considered as comment
# no comments are allowed within the "interface" block.
#
# <service>   ::= service <service-name> [using <policy>] { <interface>+ }
# <interface> ::= interface <name> [extension] { <methods>+ } 
# <method>    ::= <rettype> <name> ( <argument>* ) <retname>;
# <extension> ::= extends <interface-name>
# <argument>  ::= <type> <name>

# in addition from producing .API files, this tool will add the description
# of the KDS interfaces to a binary database (DBM file) that other tools can
# use instead of parsing the file again ...



#$QUIET=$ENV{QUIET} or $ENV{C32_QUIET} or $ENV{C32_TOOLS_QUIET};
$QUIET=1;
$QUIET=0 if $ENV{C32_VERBOSE}=~/tidy\.pl/;

$mode=0;
$QUIET or print "tidy'ing @ARGV\n";

dbmopen %dbm, "$ENV{CLICKER}/.kdsidl",0666
  or die "cannot access/create $ENV{CLICKER}/.kdsidl DBM";

open (OUT,">$ARGV[0]") or die("cannot create output file $ARGV[0]");
select OUT;
$outname=shift @ARGV;
$outname=~ s:.*/([^/]+)$:$1:;


$QUIET or print STDERR "$ENV{CLICKER}/.kdsidl dbm created : ".(stat "$ENV{CLICKER}/.kdsidl.pag")[2]."\n";
-w "$ENV{CLICKER}/.kdsidl.pag" or die "won't have write access to kdsidl DBM";


print STDERR "cleaning up $outname:".$dbm{"<api/$outname>"}."\n";
foreach my $x (split /,/,$dbm{"<api/$outname>"}) {
  print STDERR "cleaning up $x\n";
  foreach (split /,/,$dbm{$x}) {
    print STDERR "cleaning up $_\n";
    $dbm{"$x:$_"}="";
  }
  $dbm{$x}="";
}
$dbm{"<api/$outname>"}="";



$reKdsName="[a-z][a-zA-Z\.\-]*";
$reInterface="[a-zA-Z\-]+";
$reType="[a-zA-Z\_]+[\*]*";
$reId="[a-zA-Z]+";
$sp="[\s]*";
print "#include <sys/kds.h>";

while (<>) {
  chop;

  #eatup comments ...
  while (m:/\*: and ! m:\*/:) {
    $_.=<>;
    chop;
  }
 s:/\*([^/]|/[^\*])*\*/::g; 
 s://(.*)$::g;
  

  # makes sure we'll have the whole definition of a function on the same line.
  while (/\(/ && ! /\)/) {
    $_.=<>;
    chop;
  }

  $mode==0 && do {
    # we're currently at 'top level'
    # allowed tokens are 'service <name> { ... }' and 'declare { ... } end'


    if (/service ($reKdsName)( using ($reKdsName))?\s+{/) {
      # we have the start of a service definition. Enter service mode,
      # get back the policy if any (not yet supported)
      $QUIET or print STDERR "* analyzing service $1 -- policy is $2\n";
      $mode = 1;
      $service = $1;
      $policy = $3?$3:"default";
      $dbm{"policy-$service"}=$policy;
      &start_service;
    }

    if (/\}/) {
      die "! unbalanced { .. }";
    }

    if (/declare {/) {
      print "// plain copy from $STDIN, line %.\n";
      $QUIET or print STDERR "* copying plain C code...";
      $mode = 3;
      next;
    }
	
  };


  $mode==3 && do {
    # plain declaration mode. verbatim copy of everything until 
    # '} end' is encountered (which should be alone on its line :)
    if (/\} end/) {
      $QUIET or print STDERR "* end of C mode";
      $mode = 0;
      next;
    }
    print "$_\n";
  };

  $mode==1 && do {
    # within-service mode.
    # allows interface <name> [ extends <other-name> ]
    if (/interface ($reKdsName) (extends ($reInterface))?/) {
      # a new interface definition has been found. We set up 
      # $interface, $base and call &start_interface() for 
      # interface prefix code generation.

      $QUIET or print STDERR "  +-- analyzing interface $1, extends $2\n";
      $mode=2;
      $interface=$1;
      $base = $2;
      $base =~ s/extends\s+//;
      $dbm{"base-$service:$interface"}=$base;
      $starts_with = ($base ne "")?"__\U$svc\E_\U$base\E_LAST_METHOD-1":"0";
      &start_interface;
      @methods=qw//;
      @mettype=qw//;
      @metargs=qw//;
      @metretn=qw//;
      print "enum {\n\t __\U$svc\E_\U$interface\E_NOPE=$starts_with,\n";
    }
    if (/\}/) {
      $QUIET or print STDERR "  =\n";
      &output_service_datas;
      $mode=0;
    }
  };
  $mode==2 && do {
    # within-interface mode.
    # anything we find here should be a method definition.
    # methods are expected to fit a single line...

    if (/($reType)\s+($reId)\s*\(([^\)]*)\)\s*([a-zA-Z]*)/) {

      push @methods, $2;
      push @mettype, $1;
      push @metargs, $3;
      push @metretn, $4;

      print "\t __\U$svc\E_\U$interface\E_\U$2\E,\n";

      next;

    }
    if (/\}/) {
      $QUIET or print STDERR "  |      =\n";
      print "\t __\U$svc\E_\U$interface\E_LAST_METHOD\n";
      print "};\n\n";


      for ($i=0;$i<=$#methods;$i++) {
	$QUIET or print STDERR "  |      +-- method $methods[$i] ( $metargs[$i] ) $metretn[$i]\n";
	$method=$methods[$i];
	$metargs = $metargs[$i];
	$mettype = $mettype[$i];
	$metretn = $metretn[$i];

	&analyze_method_args;
	&output_method_message;
	&output_method_call;
	&output_vtbl_method_call;
      }

      &output_interface_datas;
      $mode=1;
    }
  };
}
dbmclose %dbm;
exit 0;

sub analyze_method_args {
  my $i;
  my @tokens = split /;/,$metargs;
  @argType=qw//;
  @argName=qw//;
  foreach (@tokens) {
    $QUIET or print STDERR "<$_> : ";
    if (/($reType) ($reId)/) {
      $QUIET or print STDERR "[$1 $2] ";
      push @argType, $1;
      push @argName, $2;
      next;
    }
    if (/($reType) {(.*)\}/) {
      my $at=$1;
      $QUIET or print STDERR "multi-name argument list $2";

      foreach (split /,/,$2) {
	s/\s//g;
	$QUIET or print STDERR "[$at $_]";
	push @argType, $at;
	push @argName, $_;
      }
      $QUIET or print STDERR "\n";
    }
  }

}


sub output_method_message {
  my $i;
  print "// method $method ($metargs) returns $mettype $metretn\n";
  print "struct __\U$svc\E_$ITF\_PREFIX(_$method\_msg) {\n";
  for ($i=0; $i<= $#argName; $i++) {
    print "\t$argType[$i] $argName[$i];\n";
  }
  if ($mettype eq 'void' || $mettype eq 'status') {
    print "\n};\n";
  } else {
    $metretn or die "method $method has return type and no return name";
    print "\t$mettype $metretn; //!< return \n };\n";
  }

  $dbm{"$service:$interface"}=($dbm{"$service:$interface"})?
    ($dbm{"$service:$interface"}.','.$method):$method;
}

# generates the inline function that wraps around kdsInvoque ...
#
sub output_method_call {
  my $i;
  print "// stub for $service.$interface:$method\n";
#  print "static __inline__ ".(($mettype eq 'status')?'kStatus':$mettype)." __\U$svc\E_$ITF\_PREFIX(_$method)(";
  print "static __inline__ ".(($mettype eq 'status')?'kStatus':$mettype).
    " __\U$svc\E_$ITF\_PREFIX(\u$method)(";
  
  for ($i=0; $i<= $#argType; $i++) {
    print "$argType[$i] $argName[$i]";
    ($i!=$#argType) && print ", ";
  }
  print ")\n{\n   struct __\U$svc\E_$ITF\_PREFIX(_$method\_msg) msg={\n";

  for ($i=0; $i<=$#argType; $i++) {
    print "      $argName[$i] : $argName[$i],\n";
  }

  print "   };\n";
  if ($mettype eq 'void') {
    print "   kdsInvoque(__\U$svc\E_$ITF\_PREFIX(Client), \n";
    print "              __\U$svc\_$ITF\_$method\E, &msg);\n";
  } else {
    if ($mettype eq 'status') {
      print "   return (kdsInvoque(__\U$svc\E_$ITF\_PREFIX(Client), \n";
      print "                      __\U$svc\_$ITF\_$method\E, &msg)==KDSE_OK);\n";
    } else {
      print "   if (kdsInvoque(__\U$svc\E_$ITF\_PREFIX(Client), \n";
      print "                  __\U$svc\_$ITF\_$method\E, &msg)==KDSE_OK)\n";
      print "      return msg.$metretn;\n";
      print "   else return ($mettype)0;\n";
    }
  }
  print "}\n\n\n";
  
}

sub output_vtbl_method_call {
  my $i;
  print "// vtbl-wrapper for $service.$interface:$method\n";
  print "static __inline__ ".(($mettype eq 'status')?'kStatus':$mettype)." __\U$svc\E_$ITF\_PREFIX(_$method\_)(kdsClient *client".((@argType)?',':'');
  for ($i=0; $i<= $#argType; $i++) {
    print "$argType[$i] $argName[$i]";
    ($i!=$#argType) && print ", ";
  }
  print ")\n{\n   struct __\U$svc\E_$ITF\_PREFIX(_$method\_msg) msg={\n";

  for ($i=0; $i<=$#argType; $i++) {
    print "      $argName[$i] : $argName[$i],\n";
  }

  print "   };\n";
  if ($mettype eq 'void') {
    print "   client->methods[__\U$svc\_$ITF\_$method\E](\n";
    print "        client->selected,&msg);\n";
  } else {
    if ($mettype eq 'status') {
      print "  return  client->methods[__\U$svc\_$ITF\_$method\E](\n";
      print "        client->selected,&msg)==KDSE_OK;\n";
    } else {
      print "   if (client->methods[__\U$svc\_$ITF\_$method\E](\n";
      print "        client->selected,&msg)==KDSE_OK)\n";
      print "      return msg.$metretn;\n";
      print "   else return ($mettype)0;\n";
    }
  }
  print "}\n\n\n";
  
}


# a callback function that generates prefix code for the interface.
# declares __SVC_ITF_PREFIX(x) if not yet defined and declares
# prefix##Client as an extern kdsClient.

sub start_interface {
  $ITF="\U$interface\E";
  print "#ifndef __\U$svc\E_$ITF\_PREFIX\n";
  print "#define __\U$svc\E_$ITF\_PREFIX(x) $svc\_$interface##x\n";
  print "#endif\n";
  print "\nextern struct kdsClient *__\U$svc\E_$ITF\_PREFIX(Client);";
  $dbm{$service}=($dbm{$service})?($dbm{$service}.','.$interface):$interface;
}

sub output_interface_datas {
  print "// done with $service.$interface\n";
}

sub start_service {
  print "\n\n// declarations for service $service\n";
  $svc=$service;
  $svc=~ s/\./__/g;
  $svc=~ s/-/_/g;
  $dbm{"<api/$outname>"}=$dbm{"<api/$outname>"}?
    ($dbm{"<api/$outname>"}.",".$service):$service;
  $dbm{"whereis-$service"}="<api/$outname>";
  $dbm{"macro-$service"}=$svc;
}

sub output_service_datas {
  print "// done with $service\n";
}
