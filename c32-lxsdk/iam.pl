#!/usr/bin/perl
# renames all the users for a CVS subdir
# usage: iam <username> or just 'iam' if user name is in $USER.
@files=`find -name Root`;

$user=@ARGV?$ARGV[0]:$ENV{USER};

foreach $file (@files) {
  open ROOT,$file or die;
  $_=<ROOT>;
  close ROOT;
  s/:ext:[a-z_]+@(.*)$/:ext:$user\@$1/;
  open ROOT,">$file" or die;
  print ROOT;
  close ROOT;
}

