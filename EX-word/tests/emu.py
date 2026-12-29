#!/usr/bin/env python3
"""Makes our emulator from GW-BASIC's (Casio_Ex-word, homebrew/gwbasic/tests/emu_gw.c): emu.py emu_gw.c emu.c
Changed: our folder, our SHIFT symbols, and folders inside it. A file given as .../LEVEL9/GAME/NAME goes to \\LEVEL9\\GAME\\NAME,
any other to \\LEVEL9\\NAME. Folders and files are listed with the marks that the EX-word's OS gives them, 5 and 1."""
import sys

s = open(sys.argv[1], encoding="utf-8").read().replace("BASIC", "LEVEL9")
for old, new in (
    (r'''"=,;-3*/(8)\":?.9014+57$2>6<"''', r'''"=!,-3*/(8)\":?.9014+57@2#6'"'''),
    ("#define NF 40", "#define NF 90"), ("u8 d[400000]", "u8 d[600000]"),
    ('strncasecmp(q,"\\\\\\\\crd0\\\\LEVEL9\\\\",13)', 'strncasecmp(q,"\\\\\\\\crd0\\\\LEVEL9\\\\",14)'),
    ('if(R[0]==0x34&&(getenv("NOFOLDER")', 'if(R[0]==0x34)printf("create %s\\n",q+14);if(R[0]==0x34&&(getenv("NOFOLDER")'),
    # putting files on the card
    ("char n[64];const char*b=strrchr(v[i],'/');", "char n[128];const char*b=strstr(v[i],\"/LEVEL9/\");b=b?b+7:strrchr(v[i],'/');"),
    ("file*q=ff(n,1);q->sz", "for(char*z=n;*z;z++)if(*z=='/')*z='\\\\';file*q=ff(n,1);q->sz"),
    # listing them: a folder once, at its first file
    ("const char*q=fs[it].n+strlen(dirp);do wr(nm++,*q,1);while(*q++);wr(at,0x20,4);",
     "const char*q=fs[it].n+strlen(dirp),*e=strchr(q,'\\\\');int l=e?(int)(e-q):(int)strlen(q),j=0;"
     "if(e)for(;j<it;j++)if(fs[j].used&&!strncasecmp(fs[j].n,fs[it].n,strlen(dirp)+l+1))break;"
     "if(e&&j<it)continue;for(j=0;j<l;j++)wr(nm++,q[j],1);wr(nm,0,1);wr(at,e?5:1,4);"),
    # writing them out at the end: GAME\NAME becomes GAME-NAME
    ("sprintf(o,\"card/%s\",strrchr(fs[i].n,'\\\\')+1);",
     "const char*w=strstr(fs[i].n,\"\\\\LEVEL9\\\\\")+8;sprintf(o,\"card/%s\",w);for(char*z=o;*z;z++)if(*z=='\\\\')*z='-';"),
    ("printf(\"card: %s %d\\n\",strrchr(fs[i].n,'\\\\')+1,", "printf(\"card: %s %d\\n\",w,"),
):
    if s.count(old) != 1:
        sys.exit("emu_gw.c has changed: %d x %s" % (s.count(old), old))
    s = s.replace(old, new)
open(sys.argv[2], "w", encoding="utf-8").write(s)
