# last changes:
# pype @ 21.11.05: gcc 3.x doesn't like #undef __FAIL_RETURN(x)

package Tokens::Onerror;
use strict;
use vars qw ($VERSION @ISA);

$VERSION= '0.1';

# this package allows one to exchange informations about error blocks
# 
my $FailReturnTarget="__errorpl_handler";
my $FailReturnSetup="#undef __FAIL_RETURN\n".
  "#define __FAIL_RETURN(x) do {(void)x; goto $FailReturnTarget;} while(0)";
my $FailReturnCleanup="#undef __FAIL_RETURN\n".
  "#define __FAIL_RETURN(x) return x\n";

return 1;

sub import {
  main::quiet("Tokens::Onerror");
  return ($FailReturnTarget,$FailReturnSetup,$FailReturnCleanup);
}

sub locate_context {
  my $ctx=$main::context;
  while (!exists $ctx->{cm_onerror} && exists $ctx->{upper}) {
    $ctx=$ctx->{upper};
  }
  return $ctx if exists $ctx->{cm_onerror};
  return undef;
}

# we should call this if any errxxx() function make use of the error info.
sub useit {
  my $ctx=&locate_context();
  $ctx->{cm_onerror}->[0]='requested';
}

# collect code that will be pasted if error happens
sub insert {
  my $ctx=&locate_context();
  my $err;

  if (!defined $ctx) {
    $ctx=$main::context;
    $err=['empty'];
    $ctx->{cm_onerror}=$err;
  } else {
    $err=$ctx->{cm_onerror};
  }
  $err or die "failed to retrieve/create a proper 'cm_onerror' tag in $ctx";
  $err->[0] ne 'used' or die "internal error: 'cm_onerror' has state '$err->[0]'";
  $err->[0]='building' if @_ && $err->[0] eq 'empty';
  push @{$err},@_;
  return $#{$err};
}

# tell the current state of cm_error list.
sub getstate {
  my $ctx=locate_context();
  my $err;
  return 'none' if !defined $ctx;
  $err=$ctx->{cm_onerror};
  return $err->[0];
}

# return the content of the cm_error list and set status to 'used'.
sub listall {
  my @recovery;
  my $ctx=$main::context;
  my $err;
  while (!exists $ctx->{cm_onerror} && exists $ctx->{upper}) {
    $ctx=$ctx->{upper};
  }
  return () if !exists $ctx->{cm_onerror};
  $err=$ctx->{cm_onerror};
  $err or die "failed to retrieve a proper 'cm_onerror' tag in $ctx";
  $err->[0]='used';

  @recovery=reverse @{$err};
  pop @recovery;

  return @recovery;
}

sub write_errval {
  my $ctx=shift;
  my $depth=shift;
  my $errval=shift;
  $ctx->wrinit($depth,"#undef __FAIL\n".
	       "#define __FAIL $errval\n",
	       "#undef __FAIL_LEAVE\n".
	       "#define __FAIL_LEAVE(x) xleave(x)\n");
  
  $ctx->wrfini($depth,"#undef  __FAIL\n".
	       "#define __FAIL FAIL\n",
	       "#undef __FAIL_LEAVE\n".
	       "#define __FAIL_LEAVE(x) __FAIL_DEFAULT(x)\n");
  
}
