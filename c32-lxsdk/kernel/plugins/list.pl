# this is the plug-in for lists.

# list(<base type>) <comma-separated names>
#    declare names in the current block as being pointers to lists of 
#    base type.

# cdr <list> 
#    invokes lCdr(<list>)
#
# "car <list>"
#    invokes lCar(<base type>, <list>)
# "<list>[<numb>]" 
#    invokes lCar(<base type>,lCdr^numb(list))
#    only works with constants so far. A special case is <list>[0]
#    which resolves to lCar(<base type>,<list>)

# foreach <varname> (<varlist>) { .code... }
#    will iterate the <varlist> using <varname>.

# foreach <type> <varname> (<koList expression>) { code }
#    will iterate the list created from the expression
#    Since we do not know the whole structures declaration,
#    we need a hint on the basetype.


use Tokens::Filter;
use Tokens::Context;

$ENV{C32QUIET} or print STDERR "[list.pl]";
$QUIET=exists $ENV{C32QUIET}?$ENV{C32QUIET}:1;

my $ctx=new Tokens::Context("LIST");

$ctx->sethook(\&list_declaration_hook,'@list');
$ctx->sethook(\&foreach_block_hook,'foreach');

push @{$context->{init}},"#include <koLib/list.h>\n";

true;


sub foreach_block_hook {
  my ($mode, $tagname)=@_;
  my $code=new Tokens::Filter((@_)[2,3]);
  my ($varname,$list)=();
  my @varinfo;
  $mode eq 'BLOCK' or die "cannot use 'foreach' in $mode mode";

  $QUIET or print STDERR "rewriting ***foreach($tagname)*** in $mode context ...\n".$code->show;

  if ($code->match(0,qw(THIS FUNC LIST))) {
    # foreach <var> (<list>)
    $varname=$code->content(1);
    $listname=$code->content(2);
    @varinfo=@{&main::lookup_hooks($listname)};
    $#varinfo>2 && $varinfo[2]=~/foreach/ or 
      die "cannot apply 'foreach' on variable $listname (@varinfo):".$code->show;
    $code->content(0,'','','');
  } elsif ($code->match(0,qw(THIS WORD OPER:* FUNC LIST))) {
    # foreach <type>* <var> (<list-expr>)
    $varname=$code->content(3);
    $listname=$code->content(4);
    @varinfo=($code->content(1).'*', 0, 0, 'koList*',
	      "for (__foreach_iterator=$listname; __foreach_iterator; ".
	      "     __foreach_iterator=lCdr(__foreach_iterator))",
	      "lxCar(".$code->content(1)."*,__foreach_iterator)");
    $code->content(0,'','','','','');
  } else {
    die "invalid use of 'foreach': ".$code->show;
  }

  # @varinfo = (0:<basetype>, <hook>, <capabilities>,
  #              3:<iterator type>, 4:<iterating loop>, 5:<iterator access>)
  $QUIET or print STDERR "the list is of (".join(',',@varinfo).")\n";
  $context->{name}="/* foreach */";
  push @{$context->{init}},"$varinfo[0] $varname;",
			    "$varinfo[3] __foreach_iterator;",
			    "$varinfo[4] {",
			    "$varname = $varinfo[5];";
  push @{$context->{cleanup}},"}";
  
  # print STDERR "initialize: $context->{init} @{$context->{init}}\n";
  return 1;
}


#-------------------------------------------------------------------
# this function gets called when the "list" token is seen somewhere.
# it will try to declare what follows as a list pointer.
sub list_declaration_hook
{
    my ($mode, $tagname)=@_;
    my $code=new Tokens::Filter((@_)[2,3]);

    $QUIET or print STDERR $code->show;
    $QUIET or print STDERR "rewriting $tagname in $mode context ...\n";

    if ($code->match (0,qw(THIS LIST WORD))) {
	my $type=$code->content(1);
	$context->{hooks}->{$code->content(2)}=
	  [ $type, \&list_use_hook,
	    'foreach',
	    'koList*',
	    "for (__foreach_iterator=".$code->content(2)."; __foreach_iterator; ".
	    "     __foreach_iterator=lCdr(__foreach_iterator))",
	    "lxCar($type,__foreach_iterator)"
	  ];

	$code->content(0,'koList *');
	$QUIET or print STDERR "declaring ".$code->content(2). " as a list of $type\n";
	$code->content(1,'');
	
	if ($mode eq 'INSTR') {	
	    while($code->scan(qw(LSEP:, WORD))) {
		$context->{hooks}->{$code->content(1)}=
		  [ $type, \&list_use_hook,
		    'foreach',
		    'koList*',
		    "for (__foreach_iterator=".$code->content(1)."; __foreach_iterator; ".
		    "     __foreach_iterator=lCdr(__foreach_iterator))",
		    "lxCar($type,__foreach_iterator)"
		  ];
		$QUIET or print STDERR "declaring ".$code->content(1). " as a list of $type\n";
		$code->content(1,"* ".$code->content(1));
	    }
	}
    } elsif ($code->match (0,qw(THIS LIST FUNC))) {
	$context->{fct_retval}='koList*';
	$context->{fct_retval_listtype}=$code->content(1);
	$code->content(0,'koList *');
	$code->content(1,'');	
    } else {
      die "invalid construct list($type) $name->{type}";
    }

    $QUIET or print STDERR "done: ". $code->show ."\n";
    return 1;
}

# this function gets called when a list pointer is seen somewhere.
sub list_use_hook
{
  $QUIET or print STDERR "processing [ @_ ]\n";

    my ($mode, $tagname)=@_;
    my $code=new Tokens::Filter((@_)[2,3]);

#    $QUIET or print STDERR "rewriting list($tagname) in $mode context ...\n";
#    $QUIET or print STDERR $code->show."\n";
    if ($code->match(0,qw(THIS OPER:[ NUMB OPER::](.*)))) {
      my $num=$code->content(2);
      $code->content(0,"lxCar($tagname,","lCdr("x$num,$code->toString.
		     ")"x($num+1));
      return 1;
    } elsif ($code->match(1,qw(WORD:cdr THIS))) {
	$code->content(0,"lCdr(",$code->toString.")");
	return 1;
    } elsif ($code->match(1,qw(WORD:car THIS))) {
	$code->content(0,"lxCar($tagname,",$code->toString.")");
	return 1;
    }

    $QUIET or print STDERR "done: ".$code->show;
    return 1;
}

