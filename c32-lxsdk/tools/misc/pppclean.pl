#!/usr/bin/perl

# partial pre-processor. allow for cleaner writing of pre-processing
# constructs.
#
# every line that starts with "#!" will be processed and translated
# unknown commands are dropped.

$E="\t\t//#\n"; # ask for an erasure of the line by "make clean"
$K="\t\t//#!$c\n"; #ask for the line to be kept by "make clean"
#$A="\(([a-z]*)\)"; #anything without parentheses between ( and ) 

$FCT = "__FCT_TYPE";
$LST = "KOLIST_ITEM_TYPE";
$F8L = "__FAIL_LEAVE(x)";
$RET = "__FAIL_RETURN(x)";
$EV  = "__ERRVAR";

%translation = 
  ('type' => "^#define $FCT (.*) $K\$",
   'list' => "^#define $LST (.*) $K\$",
   'error' => "^#define $RET { .* x; goto ([a-zA-Z0-9_]+);}$K\$",
   'errvar' => "#define $EV ([^=]+)= $K",
  );

foreach $file (@ARGV) {
  @out=();
  $changes=0;
  $backup=$file;

  $backup=~ s/(([^\/]*\/)*)([^\/]+)/$2.ppp.$3/;

  print stderr  "partial preprocessing on $file:";
  open(INPUT,$file) or do { print stderr "cannot open"; next; };
  while (<INPUT>) {
    if (/\/\/\#\!([a-z]+)$/) {
      #the line must be added to the last "#! line under construction.
      $c=$1;
      $pattern=$translation{$1};
      if (/$pattern/) {
	print stderr "$c($1)";
	$temp.=",$c($1)" if $temp;
	$temp="#!$c($1)" if !$temp;
      }
      next;
    }
    if ($temp) {
      push out, $temp;
      $temp="";
    }
    push out,"#!!\n" if /\/\/\#\!$/;
    next if /\/\/\#$/;

    push out,$_;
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

#  print stderr "checking for backup file ($backup)\n";
#  system "rm $backup" if 
#    ($ENV{OSTYPE} eq "linux" && !(-e "$backup")) ;

}
print stderr "all done\n";

