module carry(input a,b,c,output cout);
wire x;
assign x = a & b;
assign cout = x | c;
endmodule
