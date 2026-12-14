#include "Voice.h"
#include <assert.h>
#include <stdlib.h>
int main(void) {
    char root[]="/tmp/cyko-XXXXXX";
    assert(mkdtemp(root) && chdir(root)==0);
    assert(ko_dir(".",0)<0);
    assert(!mkdir("archive",0700)&&!mkdir("archive/Mac",0700)&&!mkdir("archive/Mac/content",0700));
    assert(!symlink("content","archive/Mac/ep1")&&ko_dir(".",1)<0);
    int d=ko_dir(".",0);assert(d>=0);
    uint64_t g=ko_gid(251,0);
    const char *p="archive/Mac/content/" KO_FINAL;
    assert(ko_allowed(251,0,1,1,2060312,g,p));
    assert(!ko_allowed(251,0,1,0,2060312,g,p));
    assert(!ko_allowed(250,0,1,1,2060312,g,p));
    assert(!ko_allowed(999,0,1,1,2060312,g,p));
    assert(!ko_allowed(251,0,1,1,2060312,g,"../save"));
    assert(!ko_allowed(251,0,1,1,2060312,g,"archive/Mac/content/lang_en_voice.archive"));
    const char *e="archive/Mac/ep1/" KO_FINAL;
    assert(ko_allowed(251,1,1,1,2224076,ko_gid(251,1),e));
    assert(!ko_allowed(251,1,0,1,2224076,ko_gid(251,1),e));
    assert(!ko_allowed(251,1,1,0,2224076,ko_gid(251,1),e));
    assert(!ko_space(268435456,1)&&ko_space(268435457,1));
    assert(ko_file(d,g,0)==-2);
    int f=ko_file(d,g,1); assert(f>=0&&write(f,"ko",2)==2);close(f);
    char b[8]={0};
    f=ko_file(d,g,1);assert(read(f,b,2)==2&&!strcmp(b,"ko")&&write(f,"!",1)==1);close(f);
    assert(!ko_file(d,g,2));
    f=ko_file(d,g,1);assert(f>=0);close(f);
    assert(ko_file(d,g,2)<0&&!ko_file(d,g,3)&&!ko_file(d,g,3));
    f=ko_file(d,g,0);assert(read(f,b,4)==3&&!strcmp(b,"ko!"));close(f);
    char part[64];ko_name(part,g);
    assert(!symlinkat(KO_FINAL,d,part)&&ko_file(d,g,1)<0&&!ko_file(d,g,3));
    assert(!linkat(d,KO_FINAL,d,part,0)&&ko_file(d,g,1)<0&&!ko_file(d,g,3));
    const char *en=KO_EN;
    const char *text="lang_en_text.archive";
    int t=openat(d,text,O_WRONLY|O_CREAT|O_EXCL,0600); assert(t>=0); close(t);
    assert(!symlinkat(KO_FINAL,d,en)&&ko_remove_base_english(d)<0);
    assert(!unlinkat(d,en,0));
    assert(!linkat(d,KO_FINAL,d,en,0)&&ko_remove_base_english(d)<0);
    assert(!unlinkat(d,en,0));
    int efd=openat(d,en,O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(efd>=0&&write(efd,"en",2)==2);close(efd);
    assert(ko_remove_base_english(d)==1&&ko_remove_base_english(d)==0);
    assert(faccessat(d,KO_FINAL,F_OK,0)==0&&faccessat(d,text,F_OK,0)==0);
    assert(!unlinkat(d,KO_FINAL,0));
    efd=openat(d,en,O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(efd>=0&&write(efd,"en",2)==2);close(efd);
    assert(ko_remove_base_english(d)<0&&faccessat(d,en,F_OK,0)==0);
    assert(!unlinkat(d,en,0)&&!unlinkat(d,text,0));close(d);
    unlink("archive/Mac/ep1");rmdir("archive/Mac/content");rmdir("archive/Mac");rmdir("archive");chdir("/");rmdir(root);
    puts("PASS: policy / version / entitlement / space / paths / reopen / publish / collision / cleanup / links");
}
