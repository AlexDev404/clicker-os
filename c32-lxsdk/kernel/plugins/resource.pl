use Tokens::Filter;
use Tokens::Context;


$ENV{C32QUIET} or print STDERR "[resource.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my $ctx=new Tokens::Context('RESOURCE');

$ctx->sethook(\&resource_block_hook,'@resource');

return true;



# the resource block, consisting of @resource <type> as 'PNAME' { ... }
# within this block, we allow 'create', 'destroy', 'private' and 'public'.
sub resource_block_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  ($mode eq 'BLOCK' && $code->match(0,qw(THIS WORD WORD:as LITT SBLK)))
    or die "invalid syntax for '\@resource' in ".$code->show;

  $context->{resource_name}=$code->content(1);
  $context->{resource_shortname}=$code->content(3);

  $ctx->sethook(\&resource_private_block,'private');
  $ctx->sethook(\&resource_ctor,'create');
  $ctx->sethook(\&resource_dtor,'destroy');
  $ctx->sethook(\&resource_method,'method');

  $context->{naked} = 'resource';
  $code->clear();

  push @{$context->{init}}, 
    "#define $context->{resource_name}_init() ".
      "kresClassRegister($context->{resource_shortname}, &__kr_$context->{resource_name}_class)";
  
  $context->{whendone} = \&write_resource_structure;
}

sub resource_ctor {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  ($mode eq 'BLOCK' && $code->match(THIS LIST SBLK))
    or die "invalid syntax for \@resource:create";

  my $inregs=1;
  my $outregs=1;
  my @defs=();

  # process all the arguments. If '@user' magic word is found, insert
  # an extra argument for passing it. Perform registers allocation and stuff.

  do {
    if ($code->match(0,qw(WORD:@user LIST WORD))) {
      #we have a user-passed argument. call userAddress() to retrieve its
      #value if needed.
      my $basetype=$code->content(1);

      die "not enough registers to assume parameters list" if $inregs>4;
      $basetype=~s/\((.*)\)/$1/;
      $ctx->wrinit("$basetype ",$code->content(2),
		   "=userAddress(0,KPARAM$inregs(__params),KPARAM".
		   ($inregs+1).",0);");
      $inregs+=2;

    } elsif ($code->match(0,qw(WORD:@uout LIST WORD))) {
      my $basetype=$code->content(1);

      die "not enough registers to assume parameters list" if $outregs>4;
      $basetype=~s/\((.*)\)/$1/;
      $ctx->wrfini("$basetype ",$code->content(2),
		   "=userAddress(0,KPARAM$outregs(__params),KPARAM".
		   ($outregs+1).",0);");
      $inregs+=2;
    } elsif ($code->match(0,qw(WORD:@out WORD))) {
      # we have an atomic argument ... 
      die "not enough registers to assume parameters list" if $outregs>5;

      $ctx->wrfini($code->content(0)," ",$code->content(1),
		   "=KPARAM$outregs(__params);\n");
      push @defs, $code->content(0)." ".$code->content(1);
      $outregs++;
    } elsif ($code->match(0,qw(WORD WORD))) {
      # we have an atomic argument ... 
      die "not enough registers to assume parameters list" if $inregs>5;

      $ctx->wrinit($code->content(0)," ",$code->content(1),
		   "=KPARAM$inregs(__params);\n");
      push @defs, $code->content(0)." ".$code->content(1);
      $inregs++;

    } else {
      die "cannot understand argument in ".$code->show();
    }
  } while ($code->scan(0,qw(LSEP)));

  $code=new Tokens::Filter((@_)[2,3]);
  $code->match(THIS LIST SBLK);
  $code->content(0,'kresDescriptor*',"__kr_$context->{resource_name}_create",
		 "(kResource* this, kresParams* __params)");

}

sub resource_dtor {

}
