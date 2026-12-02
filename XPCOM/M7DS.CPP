/* Stage 57 test harness for unmodified Mozilla M7 data structures. */
#include "NSDEQUE.H"
#include "NSBTREE.H"
#include "NSRBTREE.H"
#include <stdio.h>

class IntNode : public nsNode {
public:
 int value;
 IntNode(int v): value(v) {}
 virtual ~IntNode() {}
 virtual PRBool operator<(const nsNode &n) const {return value < ((const IntNode&)n).value;}
 virtual PRBool operator==(const nsNode &n) const {return value == ((const IntNode&)n).value;}
};
#define CHECK(c,n) do {if(!(c)){printf("M7DS FAIL %d\n",n);return n;}} while(0)
int main(void) {
  int v[50];
  nsDeque d(0); int i;
  for (i=0;i<50;i++){v[i]=i; d.Push(&v[i]);}
  CHECK(d.GetSize()==50,1);
  for (i=0;i<50;i++) CHECK(d.PopFront()==&v[i],2);
  CHECK(d.GetSize()==0,3);
  d.Push(&v[1]); d.PushFront(&v[2]);
  CHECK(d.PopFront()==&v[2] && d.Pop()==&v[1],4);
  puts("M7DS original nsDeque PASS");
  IntNode a(10),b(5),c(15),probe(5);
  nsBTree tree;
  CHECK(tree.Add(a)==&a,5);
  CHECK(tree.Add(b)==&b && tree.Add(c)==&c,6);
  CHECK(tree.Find(probe)==&b,7);
  CHECK(tree.First()==&b && tree.Last()==&c,8);
  puts("M7DS original nsBTree PASS");
  IntNode r1(10),r2(5),r3(15),r4(12),rprobe(12);
  nsRBTree rb;
  CHECK(rb.Add(r1)==&r1,9);
  CHECK(rb.Add(r2)==&r2 && rb.Add(r3)==&r3 && rb.Add(r4)==&r4,10);
  CHECK(rb.Find(rprobe)==&r4,11);
  CHECK(rb.First()==&r2 && rb.Last()==&r3,12);
  puts("M7DS original nsRBTree PASS");
  puts("M7DS ALL TESTS PASS");
  return 0;
}
