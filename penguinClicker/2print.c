
#include <stdio.h>

testint(int i)
{
  int x,y,z;
  x=i;
  z=++x;
  y=++z;
  printf("x@%x, y@%x, z@%x\n",&x,&y,&z);
  return y;
}

teststruct()
{
  struct point {
    int x,y,z;
  } p;
  
  p=(struct point){0,0,0};
  p.x=1;
  p.y=++p.x;
  p.z=++p.y;
  return p.z;
}



main()
{

#ifdef STACK_PER_REGNUM
  printf("STACK_PER_REGNUM = %i\n",STACK_PER_REGNUM);
#else
  printf("STACK_PER_REGNUM undefined\n");
#endif
#ifdef FRAME_PER_REGNUM
  printf("FRAME_PER_REGNUM = %i\n",FRAME_PER_REGNUM);
#else
  printf("FRAME_PER_REGNUM undefined\n");
#endif
#ifdef MAX_REGS_PER_ADDRESS
  printf("MAX_REGS_PER_ADDRESS = %i\n",MAX_REGS_PER_ADDRESS);
#else
  printf("MAX_REGS_PER_ADDRESS undefined\n");
#endif

}
------ NO OPTIMISATION --------

stack.o:     file format elf32-i386

Disassembly of section .text:

00000000 <testint>:
   0:	55                   	push   %ebp
   1:	89 e5                	mov    %esp,%ebp
   3:	83 ec 18             	sub    $0x18,%esp
   6:	8b 45 08             	mov    0x8(%ebp),%eax
   9:	89 45 fc             	mov    %eax,0xfffffffc(%ebp)
   c:	ff 45 fc             	incl   0xfffffffc(%ebp)
   f:	8b 45 fc             	mov    0xfffffffc(%ebp),%eax
  12:	89 45 f4             	mov    %eax,0xfffffff4(%ebp)
  15:	ff 45 f4             	incl   0xfffffff4(%ebp)
  18:	8b 45 f4             	mov    0xfffffff4(%ebp),%eax
  1b:	89 45 f8             	mov    %eax,0xfffffff8(%ebp)
  1e:	8d 45 f4             	lea    0xfffffff4(%ebp),%eax
  21:	50                   	push   %eax
  22:	8d 45 f8             	lea    0xfffffff8(%ebp),%eax
  25:	50                   	push   %eax
  26:	8d 45 fc             	lea    0xfffffffc(%ebp),%eax
  29:	50                   	push   %eax
  2a:	68 00 00 00 00       	push   $0x0
  2f:	e8 fc ff ff ff       	call   30 <testint+0x30>
  34:	83 c4 10             	add    $0x10,%esp
  37:	8b 55 f8             	mov    0xfffffff8(%ebp),%edx
  3a:	89 d0                	mov    %edx,%eax
  3c:	eb 02                	jmp    40 <testint+0x40>
  3e:	89 f6                	mov    %esi,%esi
  40:	89 ec                	mov    %ebp,%esp
  42:	5d                   	pop    %ebp
  43:	c3                   	ret    
  44:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
  4a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi

00000050 <teststruct>:
  50:	55                   	push   %ebp
  51:	89 e5                	mov    %esp,%ebp
  53:	83 ec 18             	sub    $0x18,%esp
  56:	c7 45 f4 00 00 00 00 	movl   $0x0,0xfffffff4(%ebp)
  5d:	c7 45 f8 00 00 00 00 	movl   $0x0,0xfffffff8(%ebp)
  64:	c7 45 fc 00 00 00 00 	movl   $0x0,0xfffffffc(%ebp)
  6b:	c7 45 f4 01 00 00 00 	movl   $0x1,0xfffffff4(%ebp)
  72:	ff 45 f4             	incl   0xfffffff4(%ebp)
  75:	8b 45 f4             	mov    0xfffffff4(%ebp),%eax
  78:	89 45 f8             	mov    %eax,0xfffffff8(%ebp)
  7b:	ff 45 f8             	incl   0xfffffff8(%ebp)
  7e:	8b 45 f8             	mov    0xfffffff8(%ebp),%eax
  81:	89 45 fc             	mov    %eax,0xfffffffc(%ebp)
  84:	8b 55 fc             	mov    0xfffffffc(%ebp),%edx
  87:	89 d0                	mov    %edx,%eax
  89:	eb 05                	jmp    90 <teststruct+0x40>
  8b:	90                   	nop    
  8c:	8d 74 26 00          	lea    0x0(%esi,1),%esi
  90:	89 ec                	mov    %ebp,%esp
  92:	5d                   	pop    %ebp
  93:	c3                   	ret    
  94:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
  9a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi

000000a0 <main>:
  a0:	55                   	push   %ebp
  a1:	89 e5                	mov    %esp,%ebp
  a3:	83 ec 08             	sub    $0x8,%esp
  a6:	83 c4 f4             	add    $0xfffffff4,%esp
  a9:	68 12 00 00 00       	push   $0x12
  ae:	e8 fc ff ff ff       	call   af <main+0xf>
  b3:	83 c4 10             	add    $0x10,%esp
  b6:	83 c4 f4             	add    $0xfffffff4,%esp
  b9:	68 2e 00 00 00       	push   $0x2e
  be:	e8 fc ff ff ff       	call   bf <main+0x1f>
  c3:	83 c4 10             	add    $0x10,%esp
  c6:	83 c4 f4             	add    $0xfffffff4,%esp
  c9:	68 60 00 00 00       	push   $0x60
  ce:	e8 fc ff ff ff       	call   cf <main+0x2f>
  d3:	83 c4 10             	add    $0x10,%esp
  d6:	89 ec                	mov    %ebp,%esp
  d8:	5d                   	pop    %ebp
  d9:	c3                   	ret    
------ OPTIMISATION O1 --------

stack.o:     file format elf32-i386

Disassembly of section .text:

00000000 <testint>:
   0:	55                   	push   %ebp
   1:	89 e5                	mov    %esp,%ebp
   3:	83 ec 18             	sub    $0x18,%esp
   6:	8b 45 08             	mov    0x8(%ebp),%eax
   9:	89 45 f4             	mov    %eax,0xfffffff4(%ebp)
   c:	ff 45 f4             	incl   0xfffffff4(%ebp)
   f:	8b 45 f4             	mov    0xfffffff4(%ebp),%eax
  12:	89 45 fc             	mov    %eax,0xfffffffc(%ebp)
  15:	ff 45 fc             	incl   0xfffffffc(%ebp)
  18:	8b 45 fc             	mov    0xfffffffc(%ebp),%eax
  1b:	89 45 f8             	mov    %eax,0xfffffff8(%ebp)
  1e:	8d 45 fc             	lea    0xfffffffc(%ebp),%eax
  21:	50                   	push   %eax
  22:	8d 45 f8             	lea    0xfffffff8(%ebp),%eax
  25:	50                   	push   %eax
  26:	8d 45 f4             	lea    0xfffffff4(%ebp),%eax
  29:	50                   	push   %eax
  2a:	68 00 00 00 00       	push   $0x0
  2f:	e8 fc ff ff ff       	call   30 <testint+0x30>
  34:	8b 45 f8             	mov    0xfffffff8(%ebp),%eax
  37:	89 ec                	mov    %ebp,%esp
  39:	5d                   	pop    %ebp
  3a:	c3                   	ret    
  3b:	90                   	nop    
  3c:	8d 74 26 00          	lea    0x0(%esi,1),%esi

00000040 <teststruct>:
  40:	55                   	push   %ebp
  41:	89 e5                	mov    %esp,%ebp
  43:	83 ec 18             	sub    $0x18,%esp
  46:	c7 45 f4 02 00 00 00 	movl   $0x2,0xfffffff4(%ebp)
  4d:	c7 45 f8 03 00 00 00 	movl   $0x3,0xfffffff8(%ebp)
  54:	c7 45 fc 03 00 00 00 	movl   $0x3,0xfffffffc(%ebp)
  5b:	b8 03 00 00 00       	mov    $0x3,%eax
  60:	89 ec                	mov    %ebp,%esp
  62:	5d                   	pop    %ebp
  63:	c3                   	ret    
  64:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
  6a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi

00000070 <main>:
  70:	55                   	push   %ebp
  71:	89 e5                	mov    %esp,%ebp
  73:	83 ec 08             	sub    $0x8,%esp
  76:	83 c4 f4             	add    $0xfffffff4,%esp
  79:	68 12 00 00 00       	push   $0x12
  7e:	e8 fc ff ff ff       	call   7f <main+0xf>
  83:	83 c4 f4             	add    $0xfffffff4,%esp
  86:	68 2e 00 00 00       	push   $0x2e
  8b:	e8 fc ff ff ff       	call   8c <main+0x1c>
  90:	83 c4 20             	add    $0x20,%esp
  93:	83 c4 f4             	add    $0xfffffff4,%esp
  96:	68 60 00 00 00       	push   $0x60
  9b:	e8 fc ff ff ff       	call   9c <main+0x2c>
  a0:	89 ec                	mov    %ebp,%esp
  a2:	5d                   	pop    %ebp
  a3:	c3                   	ret    
------ OPTIMISATION O2 --------

stack.o:     file format elf32-i386

Disassembly of section .text:

00000000 <testint>:
   0:	55                   	push   %ebp
   1:	89 e5                	mov    %esp,%ebp
   3:	83 ec 18             	sub    $0x18,%esp
   6:	8b 45 08             	mov    0x8(%ebp),%eax
   9:	8d 50 01             	lea    0x1(%eax),%edx
   c:	89 55 f4             	mov    %edx,0xfffffff4(%ebp)
   f:	83 c0 02             	add    $0x2,%eax
  12:	89 45 fc             	mov    %eax,0xfffffffc(%ebp)
  15:	89 45 f8             	mov    %eax,0xfffffff8(%ebp)
  18:	8d 45 fc             	lea    0xfffffffc(%ebp),%eax
  1b:	50                   	push   %eax
  1c:	8d 45 f8             	lea    0xfffffff8(%ebp),%eax
  1f:	50                   	push   %eax
  20:	8d 45 f4             	lea    0xfffffff4(%ebp),%eax
  23:	50                   	push   %eax
  24:	68 00 00 00 00       	push   $0x0
  29:	e8 fc ff ff ff       	call   2a <testint+0x2a>
  2e:	8b 45 f8             	mov    0xfffffff8(%ebp),%eax
  31:	89 ec                	mov    %ebp,%esp
  33:	5d                   	pop    %ebp
  34:	c3                   	ret    
  35:	8d 74 26 00          	lea    0x0(%esi,1),%esi
  39:	8d bc 27 00 00 00 00 	lea    0x0(%edi,1),%edi

00000040 <teststruct>:
  40:	55                   	push   %ebp
  41:	89 e5                	mov    %esp,%ebp
  43:	83 ec 18             	sub    $0x18,%esp
  46:	c7 45 f4 02 00 00 00 	movl   $0x2,0xfffffff4(%ebp)
  4d:	c7 45 f8 03 00 00 00 	movl   $0x3,0xfffffff8(%ebp)
  54:	c7 45 fc 03 00 00 00 	movl   $0x3,0xfffffffc(%ebp)
  5b:	b8 03 00 00 00       	mov    $0x3,%eax
  60:	89 ec                	mov    %ebp,%esp
  62:	5d                   	pop    %ebp
  63:	c3                   	ret    
  64:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
  6a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi

00000070 <main>:
  70:	55                   	push   %ebp
  71:	89 e5                	mov    %esp,%ebp
  73:	83 ec 08             	sub    $0x8,%esp
  76:	83 c4 f4             	add    $0xfffffff4,%esp
  79:	68 12 00 00 00       	push   $0x12
  7e:	e8 fc ff ff ff       	call   7f <main+0xf>
  83:	83 c4 f4             	add    $0xfffffff4,%esp
  86:	68 2e 00 00 00       	push   $0x2e
  8b:	e8 fc ff ff ff       	call   8c <main+0x1c>
  90:	83 c4 20             	add    $0x20,%esp
  93:	83 c4 f4             	add    $0xfffffff4,%esp
  96:	68 60 00 00 00       	push   $0x60
  9b:	e8 fc ff ff ff       	call   9c <main+0x2c>
  a0:	89 ec                	mov    %ebp,%esp
  a2:	5d                   	pop    %ebp
  a3:	c3                   	ret    
------ OPTIMISATION O6 --------

stack.o:     file format elf32-i386

Disassembly of section .text:

00000000 <testint>:
   0:	55                   	push   %ebp
   1:	89 e5                	mov    %esp,%ebp
   3:	83 ec 18             	sub    $0x18,%esp
   6:	8b 45 08             	mov    0x8(%ebp),%eax
   9:	8d 50 01             	lea    0x1(%eax),%edx
   c:	89 55 f4             	mov    %edx,0xfffffff4(%ebp)
   f:	83 c0 02             	add    $0x2,%eax
  12:	89 45 fc             	mov    %eax,0xfffffffc(%ebp)
  15:	89 45 f8             	mov    %eax,0xfffffff8(%ebp)
  18:	8d 45 fc             	lea    0xfffffffc(%ebp),%eax
  1b:	50                   	push   %eax
  1c:	8d 45 f8             	lea    0xfffffff8(%ebp),%eax
  1f:	50                   	push   %eax
  20:	8d 45 f4             	lea    0xfffffff4(%ebp),%eax
  23:	50                   	push   %eax
  24:	68 00 00 00 00       	push   $0x0
  29:	e8 fc ff ff ff       	call   2a <testint+0x2a>
  2e:	8b 45 f8             	mov    0xfffffff8(%ebp),%eax
  31:	89 ec                	mov    %ebp,%esp
  33:	5d                   	pop    %ebp
  34:	c3                   	ret    
  35:	8d 74 26 00          	lea    0x0(%esi,1),%esi
  39:	8d bc 27 00 00 00 00 	lea    0x0(%edi,1),%edi

00000040 <teststruct>:
  40:	55                   	push   %ebp
  41:	89 e5                	mov    %esp,%ebp
  43:	83 ec 18             	sub    $0x18,%esp
  46:	c7 45 f4 02 00 00 00 	movl   $0x2,0xfffffff4(%ebp)
  4d:	c7 45 f8 03 00 00 00 	movl   $0x3,0xfffffff8(%ebp)
  54:	c7 45 fc 03 00 00 00 	movl   $0x3,0xfffffffc(%ebp)
  5b:	b8 03 00 00 00       	mov    $0x3,%eax
  60:	89 ec                	mov    %ebp,%esp
  62:	5d                   	pop    %ebp
  63:	c3                   	ret    
  64:	8d b6 00 00 00 00    	lea    0x0(%esi),%esi
  6a:	8d bf 00 00 00 00    	lea    0x0(%edi),%edi

00000070 <main>:
  70:	55                   	push   %ebp
  71:	89 e5                	mov    %esp,%ebp
  73:	83 ec 08             	sub    $0x8,%esp
  76:	83 c4 f4             	add    $0xfffffff4,%esp
  79:	68 12 00 00 00       	push   $0x12
  7e:	e8 fc ff ff ff       	call   7f <main+0xf>
  83:	83 c4 f4             	add    $0xfffffff4,%esp
  86:	68 2e 00 00 00       	push   $0x2e
  8b:	e8 fc ff ff ff       	call   8c <main+0x1c>
  90:	83 c4 20             	add    $0x20,%esp
  93:	83 c4 f4             	add    $0xfffffff4,%esp
  96:	68 60 00 00 00       	push   $0x60
  9b:	e8 fc ff ff ff       	call   9c <main+0x2c>
  a0:	89 ec                	mov    %ebp,%esp
  a2:	5d                   	pop    %ebp
  a3:	c3                   	ret    
