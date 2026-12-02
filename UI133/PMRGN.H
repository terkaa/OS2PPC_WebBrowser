/* M7 nsIRegion implementation using OS/2 GPI regions.
 * The PM GPI region operations follow the original Warpzilla approach
 * (John Fairhurst, 1999). No X11/Win32 region code is used.
 */
#ifndef M7_PM_REGION_H
#define M7_PM_REGION_H
#define INCL_PM
#include <os2.h>
#include "NSIREGC2.H"
class PMRegion : public nsIRegion {
public:
  PMRegion();
  virtual ~PMRegion();
  NS_DECL_ISUPPORTS
  virtual nsresult Init(void);
  virtual void SetTo(const nsIRegion& aRegion);
  virtual void SetTo(PRInt32, PRInt32, PRInt32, PRInt32);
  virtual void Intersect(const nsIRegion&);
  virtual void Intersect(PRInt32, PRInt32, PRInt32, PRInt32);
  virtual void Union(const nsIRegion&);
  virtual void Union(PRInt32, PRInt32, PRInt32, PRInt32);
  virtual void Subtract(const nsIRegion&);
  virtual void Subtract(PRInt32, PRInt32, PRInt32, PRInt32);
  virtual PRBool IsEmpty(void);
  virtual PRBool IsEqual(const nsIRegion&);
  virtual void GetBoundingBox(PRInt32*, PRInt32*, PRInt32*, PRInt32*);
  virtual void Offset(PRInt32, PRInt32);
  virtual PRBool ContainsRect(PRInt32, PRInt32, PRInt32, PRInt32);
  NS_IMETHOD GetRects(nsRegionRectSet**);
  NS_IMETHOD FreeRects(nsRegionRectSet*);
  NS_IMETHOD GetNativeRegion(void*& aRegion) const;
  NS_IMETHOD GetRegionComplexity(nsRegionComplexity&) const;
private:
  HRGN mRegion;
  LONG mType;
  PRBool mOwnPS;
  void RectOp(LONG, PRInt32, PRInt32, PRInt32, PRInt32);
  void RegionOp(LONG, const nsIRegion&);
};
PMRegion* M7NewRegion(); /* returned with one XPCOM reference */
#endif
