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
use strict;
use Tokens::Filter;
use Tokens::Context;
use Tokens::Onerror;

$ENV{C32QUIET} or print STDERR "[error.pl]";
my $QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my ($FailReturnTarget,$FailReturnSetup,$FailReturnCleanup)=Tokens::Onerror::import();

my $ctx=new Tokens::Context('error');
$ctx->sethook(\&onerror,'@error');
$ctx->sethook(\&justexit,'xleave');
$ctx->sethook(\&useonerror,'errsign','errka','errkancel','errlog');
return 1;

my $err_id=1;

sub retrieve_function_context {
  my $tagname=shift;
  my $d=$ctx->depth();
  $QUIET or print STDERR "context '$main::context->{name}' has depth $d\n";
  $d or die "cannot have '$tagname' at toplevel!\n";

  my $function=$ctx->depth($d-1);

  # this is needed for environments like 'group', etc.
  while ($function->{naked} && $d>0) {
    $d--;
    $function=$ctx->depth($d-1);
    $QUIET or print STDERR "[$d] was naked: $function->{naked}";
  }
  return ($d, $function);
}


sub useonerror {
  
  print STDERR "[error.pl] \@error block is now requested by @_\n";
  Tokens::Onerror::useit();
  return 1;
}


# the '@error = <some_expression>' form can be used in the function to set the
# default value when the function fails. This can help avoiding the usual "(typeof(...)) 0"
# that is automatically assumed when 'xleave' is somewhere encountered in the function's body.
# E.g. if you want the value '-1' to be used as an error reply, you can just do
# int myFunction()
# {
#    @error=(-1);
#    ...
# }
sub seterrval {
  my $errval=shift;
  my $fdepth=shift;
  my $function=shift;

  die "someone already defined the error value to $function->{error_returntype}"
    if exists $function->{error_returntype};
  
  $ctx->wrinit($fdepth-1,"#undef __FAIL\n".
	       "#define __FAIL $errval\n",
	       "#undef __FAIL_LEAVE\n".
	       "#define __FAIL_LEAVE(x) xleave(x)\n");
  
  $ctx->wrfini($fdepth-1,"#undef  __FAIL\n".
	       "#define __FAIL FAIL\n",
	       "#undef __FAIL_LEAVE\n".
	       "#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)\n");

  $function->{error_returntype}="typeof($errval)";
}


sub handle_error_block {
  my $code=shift;
  my $fdepth=shift;
  my $function=shift;

  $QUIET or print STDERR "\@error used to define error handling block on ".$code->show." \n";

  print STDERR "[error.pl]target=$FailReturnTarget\n";
  $code->content(0,"$FailReturnTarget:");
  $ctx->wrinit($fdepth-1,$FailReturnSetup);
  ## \todo:
  ## retrieve some 'onerror' information from the context dictionnary and
  ## outputs it at fini of the @error block. E.g. the 'resource.pl' plugin
  ## might want to have 'if (this) kfree(this)' on create method errors...
  ## It might also want to know whether such a code block has been issued
  ## (because of user-typed @error {...}), or if it should request the block
  ## to be written.
  if (Tokens::Onerror::getstate() ne 'none') {
    print STDERR "[error.pl]: pasting prepared error recovery code\n";
    $ctx->write(0,Tokens::Onerror::listall());
  }

  
  $ctx->wrfini($fdepth-1,$FailReturnCleanup);
  $ctx->wrfini(0,"return __FAIL;");
  return 1;
}



sub onerror {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my @f=&retrieve_function_context();

  if ($mode eq 'INSTR') {
    if ($code->match(0,qw(THIS OPER:= LIST))) {

      $QUIET or print STDERR "\@error used to set error value on";
      &seterrval($code->content(2),@f);
      $code->content(0,'','','');
      return 0;

    } else {die "invalid use of $tagname in '$mode' mode: ". $code->show();}
  } elsif ($mode eq 'BLOCK') {
    if ($code->match(0,qw(THIS SBLK))) {
      return &handle_error_block($code, @f);
    } elsif ($code->match(0,qw(THIS LIST SBLK))) {
      &seterrval($code->content(1),@f);
      $code->content(1,'');
      return &handle_error_block($code,@f);
    } else {die "invalid use of $tagname in '$mode' mode:".$code->show();}
  } else {die "invalid use of $tagname in '$mode' mode:". $code->show();}
  return 1;
}


# this is for xleave() code ... We retrieve the context that contains the 
# function and try to locate the "error_returntype" from there. If no "error_returntype"
# information is found, we simply use the type of the 'xleave' parameter to guess the type.
#
# In order to avoid the need for a specific lookup at the return type when using 
# errlog(), errsign(), etc. we will assume that the first occurence of xleave(<something>)
# will use <something> to tell the return type to all the occurence of err<something>() 
# within the function.
sub justexit {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);

  $mode eq 'INSTR' or die "unexpected $tagname in mode '$mode'";

  if ($code->match(0,qw(THIS LIST))) {
    my ($d,$function)=&retrieve_function_context('xleave');

    $QUIET or print STDERR "identified level-$d context '$function->{name}'\n";
    if (!exists $function->{error_returntype}) {
      $ctx->wrinit($d-1,"#undef __FAIL\n".
		   "#define __FAIL (typeof(".$code->content(1).")) FAIL\n",
		   "#undef __FAIL_LEAVE\n".
		   "#define __FAIL_LEAVE(x) xleave(x)\n");
      
      $ctx->wrfini($d-1,"#undef  __FAIL\n".
		   "#define __FAIL FAIL\n",
		  "#undef __FAIL_LEAVE\n".
		   "#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)\n");
      $function->{error_returntype}="typeof(".$code->content(1).")";
      $QUIET or print STDERR "assumed xleave and return type as of ".$code->content(1)."\n";
    }
  } else {
    die "invalid use of xleave()\n";
  }
  return 1;
}
