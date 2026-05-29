int mult(int a, int b) // FUNCTION 
{ 
 return a * b;
} 
 
 
int main() 
{ 
 /* 
  LONG 
  COMMENT 
 */ 
 
 const int d = 10; 
 int c = 1;  
 float f; 
 
 for (int i = 0; i < 10; i++) 
 { 
  f += 1.5; 
   
  if (i % 2 == 1) 
  { 
     f -= 1; 
  } 
  else 
  { 
   c = mult(c, 2); 
  } 
 } 
}
