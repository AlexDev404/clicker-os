use Tokens::Filter;
use Tokens::Context;


$ENV{C32QUIET} or print STDERR "[driver.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my $ctx= new Tokens::Context('DRIVER');

$ctx->sethook(\&driver_block_hook,'@driver');

true;

# the driver description is enclosed in a @driver <name> = { ... }
# block. From its content, we will automatically generate drvnfo.asm
# which can then be used as a KEXT.
sub driver_block_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'BLOCK' or die "unexpected 'server' in mode '$mode'";

  $code->match(0,qw(THIS SBLK)) or
    die "invalid use of $tagname in ".$code->show;

  $ctx->sethook(\&driver_bus,'bus');
  $ctx->sethook(\&driver_features,'request','provide','support');
  $context->{naked}='@driver';
  $context->{whendone}=\&write_kext;
  $context->{features}=[];
  $code->content(0,'','');
}

sub driver_bus {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  ($mode eq 'INSTR' && $code->match(0,qw(THIS OPER:: LITT EOI)))
    or die "invalid of \@driver:$tagname in ".$code->show;
  my $busname = $code->content(2);
  $busname =~ s/^"(.*)"$/'$1'/;
  $context->{busname}=$busname;
  
  $code->clear();
}

sub driver_features {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  my %translator=('DRIVER.request'=>'0x40',
		  'DRIVER.provide'=>'0x80',
		  'DRIVER.support'=>'0xC0',
		 );
		  
#  print STDERR $code->show."\n";


  ($mode eq 'INSTR' && $code->match(0,qw(THIS OPER:: LITT)))
    or die "invalid use of \@driver:$tagname in ".$code->show;
  $code->scan(qw(OPER::));
  do {
    $QUIET or print STDERR $code->show."\n";
    if ($code->match(0,qw(LITT LIST))) {
      $QUIET or print STDERR "we have $tagname feature with extra-byte(s)";
      my $featname=$code->content(0);
      my $featval=$code->content(1);

      $featname=~s/^"(.*)"$/'$1'/;
      $featval=~ s/\((.*)\)/$1/;
      my @featvals=split(/,/,$featval);
      my $bytecount=length($featname)+$#featvals;
      push @{$context->{features}},
	"db $translator{$tagname} | $bytecount, $featname,".
	  " 0, $featval\n";
    } elsif ($code->match(0,qw(LITT))) {
      $QUIET or print STDERR "we just have a $tagname feature name.";
      my $featname=$code->content(0);
      $featname=~s/^"(.*)"$/'$1'/;
      my $bytecount=length($featname)-1;
      push @{$context->{features}},
	"db $translator{$tagname} | $bytecount, $featname, 0\n";

      $QUIET or print STDERR "name = $featname\n";
    } else {
      $QUIET or print STDERR "dunno what to do with ".$code->show."\n";
      last;
    }
  } while ($code->scan(qw(LSEP)));
  $code->clear();
  return 0;
}

sub write_kext {
  open ASM,">.drvnfo.asm" or die "cannot open .drvnfo.asm";
  my $features=$#{$context->{features}}+1;
  print ASM <<___
[org 0]
header:
        db bus-data, feature-data, $features, 0
data:
bus:
        db $context->{busname},0
feature:
        @{$context->{features}}
___
  ;

  close ASM;
}
