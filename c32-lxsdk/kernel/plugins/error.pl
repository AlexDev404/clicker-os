# this plug-in adds facilities for writing terminate-on-error code
#
# <type> <variable>=<default value> @error { resume code }
#   could be used to define how a variable should be released when 
#   some error is thrown.

# @safe <type> <variable>;
#   automatically set the variable to NULL when initialized
#   it also adds a check like "if (!<var>) kfree(<var>) in the 
#   error-cleanup section.

# @onerror { code }
#   give code that will be executed when an error is received.

# @finally { code }
#   give code that will be executed whether error is received or not

# errsign(...), errlog(...)
#   leave a message on the debug/log console and branch to error code

use Tokens::Filter;
use Tokens::Context;

$ENV{C32QUIET} or print STDERR "[error.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;


my $ctx=new Tokens::Context('error');
#$ctx->sethook(\&onerror,'@onerror');
$ctx->sethook(\&justexit,'xleave');

true;

my $err_id=1;

sub justexit {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'INSTR' or die "unexpected $tagname in mode '$mode'";

  if ($code->match(0,qw(THIS LIST))) {
    my $d=$ctx->depth();
    $QUIET or print STDERR "context '$context->{name}' has depth $d\n";
    $d or die "cannot have 'xleave' at toplevel!\n";
    my $function=$ctx->depth($d-1);

    # this is needed for environments like 'group', etc.
    while ($function->{naked} && $d>0) {
      $d--;
      $function=$ctx->depth($d-1);
      $QUIET or print STDERR "[$d] was naked: $function->{naked}";
    }

    $QUIET or print STDERR "identified level-$d context '$function->{name}'\n";
    if (!exists $function->{error_returntype}) {
      $ctx->wrinit($d-1,"#undef __FAIL\n#define __FAIL (typeof(".$code->content(1).")) 0\n",
		  "#undef __FAIL_LEAVE\n#define __FAIL_LEAVE(x) xleave(x)\n");
      
      $ctx->wrfini($d-1,"#undef  __FAIL\n#define __FAIL FAIL\n",
		  "#undef __FAIL_LEAVE\n#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)\n");
      $function->{error_returntype}="typeof(".$code->content(1).")";
    }
  } else {
    die "invalid use of xleave()\n";
  }
  return 1;
}
