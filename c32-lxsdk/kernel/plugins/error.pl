# this plug-in adds facilities for writing terminate-on-error code
#
# <type> <variable>=<default value> @error { resume code }
#   could be used to define how a variable should be released when 
#   some error is thrown.

# @errorfree <type> <variable>;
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
$ctx->sethook(\&gotofail,'errsign','errlog');
$ctx->sethook(\&onerror,'@onerror');

true;

sub gotofail {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'INSTR' or die "unexpected $tagname in mode '$mode'";

  if ($code->match(0,qw(THIS LIST))) {
    my @args = $code->lcontent(1);
    my $errcode= shift @args;
  }
