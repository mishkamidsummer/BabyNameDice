/* Compile only picker.c with -Dname_equal=counted_equal. */
#include "picker.h"
#include <assert.h>
#include <stdio.h>
#include <wchar.h>
static unsigned comparisons;
static Picker p;
static FirstName names[2951];
int counted_equal(const wchar_t *a,const wchar_t *b){
    comparisons++;
    return name_equal(a,b);
}
int main(void){
    Names set={names,2951,1};
    for(unsigned i=0;i<set.count;i++)swprintf(names[i],TEXT_LIMIT+1,L"Test%u",i);
    start_pick(&p,&set,127);
    const wchar_t *last=L"";
    for(unsigned i=0;i<100;i++){
        const wchar_t *name=draw_name(&p,0,NULL,last);
        assert(name && !name_equal(name,last));
        last=name;
    }
    printf("%u calls to name_equal for 100 uninterrupted rolls. 2951 distinct test entries, seed 127.\n",comparisons);
    return 0;
}
