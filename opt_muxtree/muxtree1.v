module uut(a, y);
input a;
output [1:0] y;
assign y = a ? (a ? 2'd1 : 2'd2) : 2'd3;
endmodule

