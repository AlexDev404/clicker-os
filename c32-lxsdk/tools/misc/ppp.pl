#!/usr/bin/perl

# partial pre-processor. allow for cleaner writing of pre-processing
# constructs.
#
# every line that starts with "#!" will be processed and translated
# unknown commands are dropped.
# you can tell whether a file needs ppp.pl to be applied by grep "\#\!"'ing
# it.

$a='<arg>';
$c='<command>';
$E=" //#\n"; # ask for an erasure of the line by "make clean"
$K=" //#!$c\n"; #ask for the line to be kept by "make clean"
#$A="\(([a-z]*)\)"; #anything without parentheses between ( and ) 

# identifies the magic function type variable, which will be used by 
# errsign(), errlog(), and __FAIL_LEAVE in general.
$FCT = "__FCT_TYPE";

#identifies the type of an item in the KOLIST. this is used by lCar()
#macro to return the proper type.
$LST = "KOLIST_ITEM_TYPE";

#see $FCT.
$F8L = "__FAIL_LEAVE(x)";

# identifies the name of the return function. By overriding it, you
# can tell what error control macros like errsign(), errlog() etc.
# must do after having called __FAIL_LEAVE. It's usually a return
# but if you use magic error( <label> ) macro, you will be able to 
# tell a label where it should go to.
$RET = "__FAIL_RETURN(x)";

# identifies the name of a variable that can be used to carry the result
# of FAIL_RETURN 's X evaluation. (if really you need so ...)
$EV  = "__ERRVAR";


# tells what pattern is applied when the #!<command>(<arg>) is detected
%translation = 
  ('type' => "#undef $F8L $E#define $F8L xleave($a,x)$E$a$K",
   'list' => "#undef $LST $E#define $LST $a $K",
   'error' => "#undef $RET $E#define $RET { $EV x; goto $a;}$K",
   'init' => "/**** modinit_h ****/",
   'errvar' => "#undef $EV $E#define $EV $a= $K",
  );

# tells what pattern is applied when #!! is detected with <command> open.
%cleanup = 
  ('type' => "#undef $F8L $E#define $F8L __FAIL_DEFAULT(x)$E",
   'list' => "#undef $LST $E",
   'error' =>"#undef $RET $E#define __FAIL_RETURN(x) return x $E",
   'errvar' => "#undef $EV $E#define $EV $E",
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
	push out,"//#!!\n";
	print stderr "cleanup($open)";
	foreach (keys %cleanup) {
	  push out, $cleanup{$_} if $open=~/<$_>/;
	}
	$open="";
#	push out, $translation{'!'};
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
	$open.="<$c>" if !($open=~/<$c>/);

	push out, $template;
	$changes++;
	print stderr "#$open";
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

