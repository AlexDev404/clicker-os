#!/usr/bin/perl

# partial pre-processor. allow for cleaner writing of pre-processing
# constructs.
#
# every line that starts with "#!" will be processed and translated
# unknown commands are dropped.

$a='<arg>';
$c='<command>';
$E="\t\t//#\n"; # ask for an erasure of the line by "make clean"
$K="\t\t//#!$c\n"; #ask for the line to be kept by "make clean"
#$A="\(([a-z]*)\)"; #anything without parentheses between ( and ) 

$FCT = "__FCT_TYPE";
$LST = "KOLIST_ITEM_TYPE";
$F8L = "__FAIL_LEAVE(x)";
$RET = "__FAIL_RETURN(x)";
$EV  = "__ERRVAR";

%translation = 
  ('type' => "#undef $FCT $E#define $FCT $a $K".
             "#undef $F8L $E#define $F8L xleave($FCT,x)$E$a$E",
   'list' => "#undef $LST $E#define $LST $a $K",
   'error' => "#undef $RET $E#define $RET { $EV x; goto $a;}$K",
   '!' => "$K#undef $LST $E#undef $FCT $E".
   "#undef $F8L $E#define $F8L __FAIL_DEFAULT(x)$E".
   "#undef $EV $E#define $EV $E#undef $RET $E#define __FAIL_RETURN(x) return x",
   'init' => "/**** modinit_h ****/",
   'errvar' => "#undef $EV $E#define $EV $a= $K"
  );

foreach $file (@ARGV) {
  @out=();
  $changes=0;
  $backup=$file;

  $backup=~ s/(([^\/]*\/)*)([^\/]+)/$2.ppp.$3/;
  print stderr "checking for backup file ($backup)\n";
  system "cp $file $backup" if 
    ($ENV{OSTYPE} eq "linux" && !(-e "$backup")) ;

  print stderr  "partial preprocessing on $file:";
  open(INPUT,$file) or do { print stderr "cannot open"; next; };
  while (<INPUT>) {
    if (/^\#\!/) {
      if (/^\#\!\!/) {
	push out, $translation{'!'};
	$changes++;
	print stderr "#";
	next;
      }
      while (/([a-z]+)\(([^\)]*)\)/) {
#	print $_."=> ($1) : ($2)";
	$c=$1;
	$a=$2;
	$template=$translation{$1};
	$template=~ s/<arg>/$a/g;
	$template=~ s/<command>/$c/g;
	push out, $template;
	$changes++;
	print stderr "#";
	s/([a-z]+)\(([^\)]*)\)(.*)/$3/;
      }
    } else {
      push out,$_;
    }
  }
  close(INPUT);
  if ($changes and open(OUTPUT,">$file")) {
    print stderr "translated\n";
    foreach (@out) {
      print OUTPUT;
    }
  } else {
    print stderr "no changes\n";
  }
}
print stderr "all done\n";

