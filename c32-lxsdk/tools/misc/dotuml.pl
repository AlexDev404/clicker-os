#!/usr/bin/perl
# makes a doxygen-generated DOT file look more like an UML file by
# grouping atomic types in the referencing node.

%atomic=(
	 "int" => ":int",
	 "char *" => ":str",
	 "void *" => ":ptr",
	 "dword" => ":u32",
	 "word" => ":u16",
	 "unsigned" => ":u32",
	 "byte" => ":u8 ",
	 "char" => ":s8 ",
	 "short" => ":s16",
	 "kStatus" => ":bol",
	 "ushort" => ":u16",
	 "ulong" => ":u32",
	 "long" => ":int",
	 "unsinged int" => ":u",
);


# for each id (Node\d+), we keep here its atomic type if it was atomic
# or its method signature if it was a method.
%replace;

# for each node id, we keep here its body.
%node;

#for each node id, we keep here its list of inlined members.
%members;

# for each node id, we keep here the list of methods to be added to the node
%methods;

@links;

@dotargs;
@myargs;
foreach(@ARGV) {
  $translate=1 if $_ eq '-Tdot';
  if (/^\-/ or $extra) {
    push @dotargs, $_ ;
    $extra=0;
  } else {
    push @myargs, $_;
  }

  if ($_ eq "-o" || $_ eq "-l") {$extra++};
}

@ARGV=@myargs;

$dotprog=`which dot`;
chomp $dotprog;
print stderr "calling $dotprog @dotargs\n";
open(DOT,"|$dotprog @dotargs") or die ("cannot find DOT");

if (translate) {

  #immediately transfer anything that is before nodes definitions
  while (<>) {
    last if $_ eq "}\n";

    print DOT if !/Node/;

    if (/(Node\d+) \-> (Node\d+) \[(.*)\];/) {
      push @links, $_;
      
      # we have a link definition
      next;
    }
    
    if(/(Node\d+) \[(.*)\];/) {
      # we have a node definition
      $nodeid=$1;
      $nodebody=$2;
      ($label)=($nodebody =~ /[^a-zA-Z]label="([^"]*)"/);
      
      #    print stderr "- identified node with label \"$label\"\n";
      $type="<<typedef>>";
      if ($label=~/[a-zA-Z_0-9]+Fct \*/ ||
	  (($type,$args)=($label=~/([^\(\)]*)\(\*\)\(([^\)]*)\)/))) {
	$replace{$nodeid}="($args): $type";
      } else {
	$replace{$nodeid}=$label if $atomic{$label};
	$node{$nodeid}=$nodebody if !$atomic{$label};
      }
      next;
    }
  }
  
  foreach(keys %replace) {
    print DOT "// $_ mapped to $replace{$_}\n";
  }
  
  foreach(@links) {
    ($fromid, $toid, $linkbody)= /(Node\d+) \-> (Node\d+) \[(.*)\];/;

    print stderr "- identified link $node{$fromid} -> $node{$toid}\n";

    ($fromid, $toid)=($toid, $fromid) if /dir=back/;

    if (($type=$replace{$toid}) && ($body=$node{$fromid})) {
      ($label)=($linkbody =~ /[^a-zA-Z]label="([^"]*)"/);
      $label=~s/\\n/,/g;


      if ($type =~ /^\(.*/) { $methods{$fromid}.=" $label $type\\l"; }
      else { $members{$fromid}.=" $label $atomic{$type}\\l"; }

#      $body =~ s/label="([^"]*)"/label="$1  $label $atomic{$type}\\l"/;
      $node{$fromid}=$body;
    } else {
      push @lnk, $_;
    }
  }

  foreach(keys %node) {
    $body=$node{$_};
    if ($members{$_} && $methods{$_}) {
      $body =~ s/label="([^"]*)"/label="$1\\n-----------\\n$members{$_}\\n-----------\\n$methods{$_}"/
    } else {
      $body =~ s/label="([^"]*)"/label="$1\\n-----------\\n$members{$_}"/
	if $members{$_};
      $body =~ s/label="([^"]*)"/label="$1\\n-----------\\n$methods{$_}"/
	if $methods{$_};
    }
    print DOT "$_ [$body];\n";
  }

  foreach(@lnk) {
    print DOT;
  }

  print DOT "}\n";
  close DOT;
} else {
  while(<>) {
    print DOT;
  }
  close DOT;
}
