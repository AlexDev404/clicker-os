@plugin "resource.pl","list.pl","error.pl","symbols.pl"

#include <sys/streams.h>
#include <mem/pgareas.h>
#include <sys/tracking.h>

enum ksCommonOps {
  KS_NOOP=0,
  KS_SEND=1,    //!< delivers a message on the remote port (4 operands required)
  KS_RECV=2,    //!< receive a message through the local port (4 operands required)
  KS_READING=4,
  KS_WRITING=8,
  KS_OPERATION=0x0f,
};

enum ksReadOps {
  KS_CHECK=4,   //!< check more pages (2 operands #pages, #returned)
  KS_WAIT4=5,   //!< wait for more pages (1 operand: #pages)
  KS_DISMISS=6, //!< dismiss pages (1 operand: #pages)
  KS_EXPORT=7,  //!< not yet available.
};

enum ksWriteOps {
  KS_PREPARE=8,
  KS_SUBMIT=9,
};

group "system.resource-class" {
  kresClass* import("port") portClass;
}

kPort _retrieve_port(unsigned port_resource)
{
   if (port_resource!=NIL_KPORT) {
     kresSegment *ks = getSysGlocals()->thread->pnfo->resources;
     kResource *kr;
     
     if (!ks) return NIL_KPORT;
     kr=kresRetrieve(ks, port_resource, 
		     portClass);
     if (!kr) return NIL_KPORT;
     else return kr->extra;
   } else {
     return kpDefault();
   }
}




@resource kernelStream as "STRM" {
  
  private {
    kPort port; // my own port
    ksBox *box;
    ksWin *win;
    unsigned mode;
  };

  create(unsigned window_size, unsigned pool_size, unsigned rwmode,
         unsigned slot) {
    //    vaddr_t win_va=INV_VADDR;
    enter(DBSCALL,"stream::create");
    /* sizeup the window to an integer number of pages */
    if (window_size & PG_SIZE) window_size=(window_size & ~PG_SIZE)+PG_SIZE;

    if (pool_size & PG_SIZE) pool_size=(pool_size & ~PG_SIZE)+PG_SIZE;
    if (!(box=ksCreateBox(pool_size/PG_SIZE))) 
      errka(0,"unable to create a %iK stream box",pool_size/1024);

    if (mode>KS_INVALID)
      errka(0,"invalid mode %i for kstream",mode);
    mode=rwmode;

    sign("building stream with %iK box and %iK window (port class @%x)\n",
	 pool_size/1024, window_size/1024, portClass);
    anykey();

    if (mode) {
      if ((port=_retrieve_port(slot))==NIL_KPORT)
          errka(0,"unable to retrieve port from resource %i", slot);
      if (!(win=ksCreateWindow(window_size/PG_SIZE,KS_USEROWNED)))
	errka(0,"unable to create a %iK stream window",window_size/1024);
      
      if (mode==KS_READER) {  
        if (!ksAttachReader(win,box,port))
	  errkancel(0,"couldn't attach rwin %x to box %x",win, box);
      } 
      if (mode==KS_WRITER) {
        if (!ksAttachWriter(win,box,port))
	  errkancel(0,"couldn't attach swin %x to box %x",win, box);
      }
    }
    leave();
  }
  
  // 0: return the port number used by this stream's end
  method getSelfID() 
  {
    return port;
  }

  // 1: return the port number used by the other stream's end
  method getRemoteID()
  {
    return box->receiver;
  }

  // 2: writer-end API
  method writing(unsigned operations, @uout(unsigned*) args)
    {
      @error=(i);
      unsigned i=0;
      enter(DBSCALL,"kstream::write");
      sign("operating on box@%x, win@%x",box,win);
      if (mode!=KS_WRITER) errka(KERR_STREAM_WRONGMODE,"not writer");
      while(operations) {
	sign("to do: %x (%i/%i)",operations,i,args.length);
	switch(operations&KS_OPERATION) {
	case KS_NOOP:
	  break;
	case KS_SEND:
	  if (args.length-i < 4) 
	    errka(KERR_PARAM,"only %i args left for KS_SEND",args.length-i);
	  /* ToDo: check user is not sending system message! */
	  if (!kpSend(box->receiver,(struct _Msg*)args+i)) errka(0,"KS_SEND failed");
	  i+=4;
	  break;
	case KS_RECV:
	  if (args.length-i < 4) 
	    errka(KERR_PARAM,"only %i args left for KS_RECV",args.length-i);
	  kpReceive(port,(struct _Msg*)args+i);
	  i+=4;
	  break;
	case KS_PREPARE:
	  if (args.length-i < 3)
	    errka(KERR_PARAM,"only %i args left for KS_PREPARE",args.length-i);
	  if ((args[i+2]=ksPrepare(box,win,args[i],args[i+1]))==-1) 
	    errka(0,"KS_PREPARE failed");
	  i+=3;
	  break;
	case KS_SUBMIT:
	  if (args.length-i < 1)
	    errka(KERR_PARAM,"only %i args left for KS_SUBMIT",args.length-i);
	  if (!ksSubmit(box,win,args[i])) errka(0,"KS_SUBMIT failed");
	  i++;
	  break;
	default:
	  errka(KERR_STREAM_WRONGMODE,"unsupported action %1x in reader mode",
		operations&KS_OPERATION);
	}
	operations=operations >> 4;
      }
      return intleave(i);
    }


  //! 3: reader-end API.
  /*! return value will be a pointer into args on the 'failed' instruction,
   *  or the value of args.length if all the operations completed succesfully.
   */
  method reading(unsigned operations, @uout(unsigned*) args)
    {
      @error=(i);
      unsigned i=0;
      //      replyto=NIL_KPORT;
      enter(DBSCALL,"kstream::read");
      sign("operating on box@%x, win@%x",box,win);
      if (mode!=KS_READER) errka(KERR_STREAM_WRONGMODE,"not reader");
      while(operations) {
	sign("to do: %x (%i/%i)",operations,i,args.length);
	switch(operations&KS_OPERATION) {
	case KS_NOOP:
	  break;
	case KS_SEND:
	  if (args.length-i < 4) 
	    errka(KERR_PARAM,"only %i args left for KS_SEND",args.length-i);
	  if (!kpSend(box->emitter,(struct _Msg*)args+i)) 
	    errka(0,"KS_SEND failed");
	  i+=4;
	  break;
	case KS_RECV:
	  if (args.length-i < 4) 
	    errka(KERR_PARAM,"only %i args left for KS_RECV",args.length-i);
	  kpReceive(port,(struct _Msg*)args+i);
	  i+=4;
	  break;
	case KS_CHECK:
	  if (args.length-i<2) errka(KERR_PARAM,"no args left for KS_CHECK");
	  sign("checking out %i pages for win@%x\n",args[i],win->vaddr);
	  if ((args[i+1]=ksCheck(box,win,args[i]))==-1) errka(0,"KS_CHECK failed");
	  sign("%i pages retrieved",args[i+1]);
	  i+=2;
	  break;
	case KS_WAIT4:
	  if (args.length-i<1) errka(KERR_PARAM,"no args left for KS_WAIT4");
	  if (!ksWaitFor(box,win,args[i])) errka(0,"KS_WAIT4 failed");
	  i++;
	  break;
	case KS_DISMISS:
	  if (args.length-i<1) errka(KERR_PARAM,"no args left for KS_DISMISS");
	  if (ksDismiss(box,win,args[i])==-1) errka(0,"KS_DISMISS failed");
	  i++;
	  break;
	default:
	  errka(KERR_STREAM_WRONGMODE,"unsupported action %1x in reader mode",
		operations&KS_OPERATION);
	}
	operations=operations >> 4;
      }
      return intleave(i);
    }

  method get_window() {
    return toUser(0,win->vaddr);
  }
}
